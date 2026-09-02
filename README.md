# pellets-sensor

This project is the software for a small device to make it easier to check the status of my wood pellet heating system. Without it, I have to go all the way down to the basement and check the fuel levels.

This device does two things:
1. Checks for the occurrence of a certain frequency. When the machine is out of fuel it will emit a series of beeps at a specific frequency and pattern. 
2. Take a picture of the fuel hopper on request to check the fuel level.

The project uses STM32 microcontrollers because, frankly, it had the better documentation, examples, and tooling.

## Software architecture

Anything that is microcontroller-specific lives under `firmware`.
All code that is not microcontroller-specific lives under `app`.

As much logic as possible lives under `app` because that makes it more portable, and way easier for me to develop with. 

## Current status

I am working a lot on theory here using renode. I am not going to buy any hardware yet until I have some reasonably working prototype. Undoubtedly, all this will fail in some way when in contact with real hardware, so expect the renode configuration to change significantly once I have bought the hardware. As such, I will not speak about the specific hardware until I have it working.
