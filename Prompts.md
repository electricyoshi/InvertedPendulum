We are going to work together to develop code to control an inverted pendulum. I'd like you to create a project plan; please read through the relevant documents and create a project plan that we can then execute.

Documents:
Hardware overview
Example code (Arduino bootloader)

SW Architecture:
1. We will run FreeRTOS on this project
2. Propose a development method. We are currently operating in VSCode, and I'd like to stay in this program rather than switching to the renesas tool if possible because I want to retain access to you (Codex). Please outline a "hello world" process that we can use for getting up and running; we don't want to implement the entire inverted pendulum code immediately, we want to start slow and work on getting serial communications up and running. I am open to developing code in VSCode with you and running the same project in the Renesas tool if necessary.
3. Debug and programming over USB / serial is preferred. We can use SWD for one-time loading, but it is a pain in HW and we want to stick to USB wherever possible.
4. Design for unit tests / regression tests. I want to use something like PyTest to run these tests after major code changes. We don't need to implement this immediately, but will need to incorporate them once we get major features in, so keep this in mind in your architecture.
4. We will run locally for now and will eventually move to git.
5. Architect the codebase in a standard and professional manner for a FreeRTOS project. The Arduino code is for reference only, we do not want to follow its single file architecture.
6. We need to retain deterministic control of the motor control loop, which includes:
- PWM control of the motor signals
- Reading from the IMU
- Calculating PID (or other) results
We will start with a loop around 50Hz, but will need to maintain the ability to easily change the loop frequency. You will need to architect the code to allow for easy changing of loop frequency and control loop constants.

Changes from Arduino bootloader:
1. We will no longer use arduino libraries, especially the software I2C libraries. I want this device configured to use HW I2C blocks associated with P400/P401.
2. The code will need to be completely refactored to run in FreeRTOS 