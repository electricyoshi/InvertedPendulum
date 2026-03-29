This document describes the PCB that our code will run on. Additional details can be found in the schematic (Inverted Pendulum v3 Schematic 20250111.pdf)

The purpose of this PCB is to control an inverted pendulum. The system contains a single DC motor, which controls a wheel. The wheel can be moved in either direction to balance the device. An IMU is present in the system for direction sensing, and is the only method of positional feedback. We will implement a control scheme (PID, or perhaps another algorithm) to control the device. 

MCU: Renesas R7FA4M1AB3CFM
The MCU can connect to a host over USB and receive commands over serial, while also sending back debug and status information to the host over serial. 

Pinout
Pin | Port # | Net | [Notes]
1 | P400 | 
2 | P401 | 
46 | P102 | SCLK | Future expansion, SAO spec
45 | P103 | SDATA | Future expansion, SAO spec
44 | P104 | IMU_INT1
48 | P100 | MOTOR_IN1
42 | P106 | MOTOR_IN2
41 | P107 | MOTOR_nSLEEP
31 | P301 | PWR_ON_N | STBC08PMR pin 2
30 | P302 | CHRG_N | STBC08PMR pin 3
53 | P104 | IMU_INT2
 

The IMU is an LSM6DSOX, 7-bit address is 0x6A
The motor driver is a TPM8837C-SO1R
