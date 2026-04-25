# QKRT Firmware 25-26

Firmware for the QKRT Battery Management System. Runs on an STM32L432KC and is in charge of monitoring the supercapacitor bank, driving the charge and discharge paths, talking to the cell-voltage IC over SPI, and exchanging messages with the main software team over UART.

## Contents

1. [What this project does](#what-this-project-does)
2. [Hardware side](#hardware-side)
3. [Firmware side](#firmware-side)
4. [Where to find stuff](#where-to-find-stuff)
5. [How to build it](#how-to-build-it)
6. [Git workflow](#git-workflow)
7. [How to use GitHub](#how-to-use-github)

## What this project does

The robot's main power comes from a battery. The problem is that the motors sometimes need a really big burst of current that the battery can't comfortably give all at once. So instead of pulling everything from the battery, we put a bank of supercapacitors in between.
You can think of supercaps as a big sponge for electricity. The battery slowly fills the sponge with charge, and when the motors need a sudden burst, they squeeze it out of the sponge instead of yanking it out of the battery. This is easier on the battery and lets us deliver way more power than the battery alone could.The QKRT robot uses a hybrid power setup. The main battery handles bulk energy, but the motors need short bursts of high current that the battery can't comfortably deliver, so we put a supercapacitor bank in between as a buffer. Our STM32 is responsible for managing that bank.

Our STM32 is the brain that decides when to fill the sponge and when to squeeze it. To do that, it has to:

1. Know how charged the sponge currently is. We have a chip (the LTC) that watches each supercap cell, and the STM32 talks to that chip to read voltages.
2. Charge the supercaps when they're low. We have a separate chip (BQ24640) that handles the actual charging, and the STM32 just turns it on or off.
3. Discharge the supercaps to the motors when needed. Same idea, different chip (LM5122) handles the boost, and the STM32 turns it on or off.
4. Connect or disconnect the supercaps from the rest of the circuit, using a pair of MOSFETs (transistors) acting as switches.
5. Talk to the main software team. They tell us when to discharge, and we tell them how charged the supercaps are.

The goal is that the rest of the robot's software just says "give me power" or "top up the caps" and the BMS handles the rest.

## Hardware side

A quick map of what's connected to what.

The robot's power flows like this: the battery feeds into a power management module that splits the power between the motors (direct line for normal driving) and the supercap charging circuit. On the discharge side, the supercaps can also feed back into the motor line through the boost converter when we want extra current.
Both the charging and discharging circuits go through MOSFET disconnect switches before reaching the supercaps, so we can fully isolate the supercap bank from the rest of the system if something goes wrong.


### STM32 pin assignments

 Function - Pin 


 SPI1 NSS (LTC chip select) - PA4
 SPI1 SCK - PA5 
 SPI1 MISO - PA6 
 SPI1 MOSI - PA7 
 USART1 TX - PA9 
 USART1 RX - PA10 
 Charge/discharge command (interrupt) - PA8 
 Discharge MOSFET enable - PA1 
 Charge MOSFET enable - PA3 



One thing to know: the STM32 can only handle voltages up to about 3.3V on its analog pins. Our supercap bank can go up to around 21.6V when fully charged. So if we ever read voltages directly with the STM32's built-in analog to digital converter (ADC), we have to scale them down first using a resistor divider, then scale them back up in the code. Right now we're letting the LTC handle voltage measurements, but if you ever switch to ADC, keep this in mind.



### UART (Talking to the main software team)
Every so often, the STM32 sends a quick text message over UART to the main software team telling them how the supercaps are doing. The message looks like this: $V,12345,1

The number after $V, is the total voltage of the supercap bank, and the 1 or 0 at the end means "currently discharging" or "currently charging."
Messages only go one way for now (BMS to main software). When the main software wants us to start or stop discharging, it doesn't send a UART message back, it just flips the PA8 pin high or low and our STM32 reacts to that. We might switch to doing it all over UART later.

## Firmware side

This is a CubeMX project. CubeMX is a tool from ST that handles the setup code (clocks, peripheral init, etc.) for us so we don't have to write it by hand. The configuration lives in L432KC-QKRT.ioc. If you want to change which pin does what, open that file in CubeIDE, make your changes, save, and CubeIDE will regenerate the setup code.

### how the code is organized

The actual firmware is split into a few small files, each one in charge of one thing. This is way easier to read than having one giant main.c with everything jammed together.
File  -  what it does

run.c - The main loop. Decides what to do every time around.
gpio.c - Turning pins on and off (for the charge/discharge MOSFETs and the LTC chip select).
spi.c - Sending and receiving data over SPI.
uart.c - Sending text messages over UART.
ltc.c - Talking to the LTC voltage sensing chip. Uses spi.c and gpio.c underneath.


main.c is short on purpose. It just does the initial setup and then calls into run.c, which is where the real logic lives.

### What the main loop does
If you open run.c, the main loop is doing this on repeat:

1. Look at a flag called discharge. If it's set to 1, turn on the discharge MOSFET. If it's 0, turn on the charge MOSFET instead.
2. Every 20 milliseconds, ask the LTC for the current voltage of every supercap cell, add them all up, and send that total to the main software team over UART.

The discharge flag gets flipped by an interrupt. An interrupt is basically a hardware-triggered "drop everything and run this code right now" signal. In our case, when the main software pulls PA8 high or low, the STM32 jumps to a tiny piece of code that just updates the discharge variable, then goes back to whatever it was doing. We keep interrupt code as short as possible so the rest of the program isn't disrupted.

## where to find stuff
Almost all the code we actually wrote lives in Core/Src (the .c files) and Core/Inc (the .h files). The Drivers folder is ST's library code, don't touch it. The Debug folder is just build output and gets regenerated every time. Pin assignments live in L432KC-QKRT.ioc. Everything else at the top level is build/IDE configuration.

## How to build it

1. Download and install STM32CubeIDE from ST's website. ( i think we used the 2019 version)
2. Open CubeIDE, then File > Open Projects from File System... and pick the folder you cloned this repo into.
3. Click the hammer icon to build. Click the green bug icon to build and flash to a connected board.


## Git workflow
Read carefully. Git is how we share code without overwriting each other's work, and there's a specific workflow we follow.

### why we use branches

Imagine you and three other people are all editing the same Word document at the same time. Whoever saves last wipes everyone else's changes. That's what would happen if we all worked directly on the same code.
The way around this is branches. A branch is your own personal copy of the project where you can change anything without affecting anyone else. When you're done, you ask the project owner to merge your branch back into the main one, and they review your changes before accepting them.

Our setup looks like this:
```
main        # the official version of the project
└── refactor/modulized     # the branch where active work is happening
    ├── docs/Rami-project  #someone's branch (this one is the README)
    ├── docs/Someone-functions  #someone else's branch
    ├── feature/uart-protocol
    └── fix/adc-divider-ratio
```
Branch names follow this pattern: type/your-name-thing or type/short-description. Common types:

- feature/ for new functionality
- fix/ for bug fixes
- docs/ for documentation changes (like a README)
- refactor/ for restructuring code without changing what it does

Lowercase, hyphens between words. The slashes are intentional, GitHub uses them to group branches together in the UI.

## how to use GitHub ( as beginner friendly as i could think of)
You only do this once per laptop. After this you can use VS Code for git stuff without ever opening a terminal.

1. Install VS Code if you don't have it .
2. Set up the language stuff you need. For this project that means installing the C/C++ extension . If you also do Python, install the Python extension and connect it to Anaconda the same way you normally would. Basically, get VS Code working the way you usually do.
3. Install the GitLens extension from the Extensions tab. This is what connects VS Code to GitHub.
4. Click the GitLens icon on the left sidebar. You'll see a GitHub logo near the top. Click it.
5. A page opens up asking you to sign in to GitHub. Sign in with your GitHub account.
6. Once it's done, go back to VS Code. You're connected.

If you close everything and look at the VS Code welcome page, you'll now have a "Clone Git Repository..." button. That's how you clone any repo from GitHub from now on.
If you can clone but later get a permission error when you try to push your changes, that means you can read the project but not write to it. Send your GitHub username to whoever owns the repo (right now that's Yehia) and ask them to add you as a collaborator under Settings > Collaborators on the repo page. Don't click "fork", forking is a different thing. forking is not the same as branching.


### cloning this repo
On the welcome page, click "Clone Git Repository...", paste this URL when it asks:
https://github.com/YehiaNoureldin/QKRT-Firmware-25-26.git
Pick a folder to save it in. VS Code will download everything and ask if you want to open the folder. Click yes. Now you have the project locally.

### switching to the right branch
When you first clone the repo, VS Code takes you on the main branch. But main is the "official, finished" version of the project that nobody works on directly. All the actual coding happens on a different branch called refactor/modulized, so that's where you want to be before you start anything.

Look at the bottom-left corner of VS Code. You'll see a small icon followed by the word main. That's telling you which branch you're currently on. Click on it.
A list of branches pops up at the top of the screen. Click origin/refactor/modulized. The files in your project on the left will update to match.
That word in the bottom-left corner should now say refactor/modulized instead of main. That's how you can always check which branch you're on.

### making your own branch
Once you're on refactor/modulized, click the branch name in the bottom-left again. This time pick "Create new branch...". Type your branch name when it asks (something like docs/your-name-project or feature/your-name-thing).
You're now on your own branch. Anything you change won't affect anyone else's work.