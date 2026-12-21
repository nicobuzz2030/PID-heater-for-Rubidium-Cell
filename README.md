# PID-heater-for-Rubidium-Cell
Code for a PID which controls a heating pad. This heating pad goes on a Rubidium cell for more efficient saturated absorption spectroscopy to be performed (SAS).

# Background
When linearly polarized light goes through a vapor cell and a magnetic field is turned on, the polarization of the light is rotated when it exits the vapor cell. This is known as the Faraday effect, and which frequencies rotate by how much depend on the hyperfine states of the material inside the vapor cell (ignoring the effect of length of travel for the light inside the cell). This information can be used to create a filter of frequencies, known as Faraday filters. Additionally, heating has been shown to increase the effectiveness of a Faraday filter, so it is of interest to make a heater for the cell. In 2305.00570v1.pdf, the reader will be able to find a more detailed description behind using Faraday filters for light. This will then enable us to do Saturated Absorption Spectroscopy (SAS).

# Project
## The Circuit
