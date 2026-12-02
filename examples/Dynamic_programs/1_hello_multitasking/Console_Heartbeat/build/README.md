
Setting up the core you are building for: 

	core=m7      # Teensy 4.0 / 4.1
	core=m0plus  # Raspberry Pi Pico (RP2040)
	core=m33     # Raspberry Pi Pico 2 (RP2350)
	
Printing machine code to terminal:

	# Output C++ buffer array and size to terminal during build
	# Set terminal_buffer=1 to enable, terminal_buffer=0 to disable
	terminal_buffer=1

Building (inside program directory): 

	cd build
   	make
