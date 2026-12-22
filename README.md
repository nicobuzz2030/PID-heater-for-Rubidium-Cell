# PID-heater-for-Rubidium-Cell
Code for a PID which controls a heating pad. This heating pad goes on a Rubidium cell for more efficient saturated absorption spectroscopy to be performed (SAS).

# Background
When linearly polarized light goes through a vapor cell and a magnetic field is turned on, the polarization of the light is rotated when it exits the vapor cell. This is known as the Faraday effect, and which frequencies rotate by how much depend on the hyperfine states of the material inside the vapor cell (ignoring the effect of length of travel for the light inside the cell). This information can be used to create a filter of frequencies, known as Faraday filters. Additionally, heating has been shown to increase the effectiveness of a Faraday filter, so it is of interest to make a heater for the cell. In 2305.00570v1.pdf, the reader will be able to find a more detailed description behind using Faraday filters for light. This will then enable us to do Saturated Absorption Spectroscopy (SAS).

# Project
## The Circuit and Procedure
![Figure 1](images/circuit.png)


The heating circuit involves two heaters which would be attached to the sides of the cell to prevent condensed deposits. These condensed deposits are very hard to remove once they have formed and ruin the cell. The above schematic can be viewed in more careful detail in the circuit pdf. The rc_ku_finder.ino file has its pin numbers are changed for which heater the PID constants are being found for as well as the the starting sampling PWM rate. A temperature probe is then put onto the heater, and the set line is changed until the heater stabilizes at 50 - 60 degrees Celsius. This program follows the Nichols-Ziegler method. When these constants are found, they are entered into the rc_pid_controller.ino for the PID loop to commence.
