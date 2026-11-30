**Project Overview:**
-The problem that we are solving is when you are trying to find parking in a city filled with parking lots and parking garages, you have no definite way of knowing if a spot is available in a parking lot until you have already entered/paid to get in. If a spot isn’t available, you might have wasted your money getting into the lot and now have to go and search for another lot with an open spot. Our system allows drivers to see the capacity of a parking lot/garage before they enter, saving them time in their search for a parking spot.
- Our system uses sensors to keep track of how many cars have entered/parked in the garage and relay the
capacity to the entrance toll to display to outside drivers how many available spots are left. Sensors and
LEDs are also used to tell other drivers if a spot is occupied or not, and notify parking garage attendants
when a car has been parked for longer than their allotted time by setting off an alarm LED. We did this
by starting a countdown timer when a car pulls into a spot and setting off alarm LEDs if the car hasn’t
left the spot at the end of the countdown.

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------
**Build Instructions:**
- FreeRTOS library built in to the Arduino Uno R4 WiFi. Used to create RTOS tasks and used components like mutexes, semaphores, interrupts, and delays. This library is built into the Arduino Uno R4 WiFi, but we needed to change \#define configUSE\_MUTEXES to 1 instead of 0. This might already be changed to 1 for others, but it wasn't for us. Once you change it to 1, the code will compile and won't have an error on any line that uses a mutex. The line to change can be found in the FreeRTOSConfig.h file.
- Servo library that can be downloaded in Arduino IDE from Arduino. Used to link servo motor to an object and control the motor arm. This library is named Servo by Michael Margolis and can be downloaded directly from the Arduino IDE.
- U8g2lib library that is used to control the displays, like initializing them, changing the font and character positioning, and writing to them. This library is named U8g2 by oliver and can be downloaded directly from the Arduino IDE.
--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------
**VERY IMPORTANT: Changes to RTOSConfig file to prevent errors with xSemaphoreCreate()**

Steps to fix xSemaphoreCreate errors on mac computers:
- Open Finder
- At the top of your screen, click Go
- Select Go to Folder
- Type this: “~/Library/Arduino15/packages/arduino/hardware/renesas_uno/
- Open the current version folder
- Navigate through the following folders: **libraries** then **Arduino_FreeRTOS** then **src**
- Open FreeRTOSConfig.h file with TextEdit or another text editor
- Search for line that says “#define configUSE_MUTEXES 0”
- Change this line to say “#define configUSE_MUTEXES 1”
- Save file


Steps to fix xSemaphoreCreate errors on windows computers:
- Open File Explorer
- Click on address bar at top and paste this line: C:\Users\YourUsername\AppData\Local\Arduino15\packages\arduino\hardware\renesas_uno\
- Open the current version folder
- Navigate through the following folders: **libraries** then **Arduino_FreeRTOS** then **src**
- Open FreeRTOSConfig.h file with Notepad or another text editor
- Search for line that says “#define configUSE_MUTEXES 0”
- Change this line to say “#define configUSE_MUTEXES 1”
- Save file

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**Hardware Components & Pinouts:**
-digital pin 0: entrance gate sensor

-digital pin 1: exit gate sensor

-digital pin 2: spot two sensor

-digital pin 3: spot one sensor

-digital pin 4: entrance green LED

-digital pin 5: entrance red LED

-digital pin 6: spot one green LED

-digital pin 7: spot one red LED

-digital pin 8: spot two green LED

-digital pin 9: spot two red LED

-digital pin 10: spot one alarm LED

-digital pin 11: exit gate servo motor

-digital pin 12: entrance gate servo motor

-digital pin 13: spot two alarm LED



-analog pin A0: entrance display SDA

-analog pin A1: entrance display SCL

-analog pin A2: spot one display SDA

-analog pin A3: spot one display SCL

-analog pin A4: spot two display SDA

-analog pin A5: spot two display SCL

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**Global Variables:**
- volatile int spotsAvailable: this integer represent the number of spots avaiable in the parking garage. This number starts at 2 and can only ever be 2, 1, or 0.
- Servo entranceGate : Name of the servo motor object for the entrance gate
- Servo exitGate : Name of the servo motor object for the exit gate
- SemaphoreHandle_t interruptSemaphoreSpotOne : name of the binary semaphore used in the ISR for spot one sensor task
- SemaphoreHandle_t interruptSemaphoreSpotTwo : name of the binary semaphore used in the ISR for spot two sensor task
- SemaphoreHandle_t spotsAvailableMutex : name of mutex that is used to protect the spotsAvailable shared data
- SemaphoreHandle_t displayMutex : name of the mutex that is used to protect the I2C buffer that prevents multiple displays from writing at the same time

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**RTOS Tasks:**
- exitGateTask(): Priotity 3 (highest): Polls exit gate sensor to open the servo motor gate when a car is detected, increase the spots available count, call the entranceLEDUpdate and entranceDisplayUpdate functions to ensure the LEDs and screen reflect how many spots are available, then close the servo motor gate. This task also doesn’t allow the exit gate motor to open if no cars have entered the garage yet. This function uses the traditional *pvParameters that all RTOS tasks use.
- entranceGateTask(): Priority 2: Polls entrance gate sensor to open the servo motor gate when a car is detected, decrement the spots available count, call the entranceLEDUpdate and entranceDisplayUpdate functions to ensure the LEDs and screen reflect how many spots are still available, then close the servo motor gate. This task will not allow a car to enter the garage if the spots available count is 0, meaning that there are no spots available for another car to park. This function uses the traditional *pvParameters that all RTOS tasks use.
- spotOneSensorTask(): Priority 1: This function operates with interrupts, so it waits for a binary semaphore to be given by the spots ISR whenever the spot one sensor detects a change (i.e. a switch from high to low or low to high). Once the task receives the semaphore, if the sensor detects a car, the green spot LED is turned off, the red spot LED is turned on, and the spot one timer is started by calling the startSpotOneTimer function. If the task detects a change and the sensor reads that no car is in the spot, the green spot LED is turned on, the red spot LED is turned off, and the display is set to say that the spot is available by calling the endSpotOneTimer function. This function uses the traditional *pvParameters that all RTOS tasks use.
- spotTwoSensorTask(): Priority 1: This function operates with interrupts, so it waits for a binary semaphore to be given by the spots ISR whenever the spot two sensor detects a change (i.e. a switch from high to low or low to high). Once the task receives the semaphore, if the sensor detects a car, the green spot LED is turned off, the red spot LED is turned on, and the spot two timer is started by calling the startSpotTwoTimer function. If the task detects a change and the sensor reads that no car is in the spot, the green spot LED is turned on, the red spot LED is turned off, and the display is set to say that the spot is available by calling the endSpotTwoTimer function. This function uses the traditional *pvParameters that all RTOS tasks use.

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**Synchronization Components:**
- We used two mutexes to protect shared resources from multiple tasks trying access at the same time. We used a spotsAvailableMutex to ensure that only one task was making a change to spotsAvaiable count at a time. We also used a displayMutex to ensure that only one tasks was trying to write to an I2C display at a time to keep from data being corrupted as it's trying to be written.
- We also used two binary semaphores to connect an ISR to the corresponding RTOS task. The semaphores are named interruptSemaphoreSpotOne and interruptSemaphoreSpotTwo and they correspond to spotOneSensorTask() and spotTwoSensorTask().

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**How the Interrupts tasks work:**
- The Arduino Uno R4 only allows for 2 external interrupt pins, so we chose the spot sensors to be the interrupt-driven tasks. The interrupts allow the task to only be executed when the sensor detects a change in the spot state.
- In the setup, the binary semaphore that are talked about in the previous section are attached to the corresponding interrupt pins and CHANGE is passed as the third argument to trigger an ISR on any change in the sensor state.
- When a sensor detects a car entering or exiting a spot (i.e. sensor changes from high to low or low to high), the corresponding ISR is started. Inside the ISR, the corresponding binary semaphore is given back and this allows the task to take the semaphore and start execution. If the semaphore isn't available (the sensor state hasn't changed) the task will stay blocked until the semaphore becomes available.
 
--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**Libraries Used**
- Servo Library: https://github.com/arduino-libraries/Servo
- OLED Display Library: https://github.com/olikraus/u8g2
- FreeRTOS Library: https://github.com/feilipu/Arduino\_FreeRTOS\_Library/tree/master
The explanations of how we found these libraries and learned what they meant is in our report, section 7, labeled "Resources and Libraries Used".

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**Servo Functions (from Servo.h):**
- attach(pin): Connects a servo object to a digital pin on the MCU.
- servoMotor.write(value): Tells your servoMotor (whatever name you gave it) to rotate to a certain angle that matches the degree value passed as an argument.

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**U8g2 Display Functions (from U8g2lib.h and Wire.h):**
- setI2CAddress(address): Sets the I2C address for each OLED display. We chose 0x3C*2 based off of examples we saw in examples section of this library.
- begin(): This intializes the OLED display hardware by creating the buffers that will be used and starting the communication with the I2C bus.
- clearBuffer(): This clears anything written on the display buffer so that new information can be written.
- setFont(): Selects the font and size that will be used when written information on each display. We chose u8g2_font_6x12_tf because we saw it used in an example in this library
- drawStr(x,y,s): Draws a text string into the display buffer at a specific location. The x and y parameters are the starting location for the string and s is the string itself.
- setCursor(x,y): Position the screen cursor at a specific location for printing something. In our case, we used this to print the spotsAvailable varaible because it wasn't possible to use drawStr(x,y,s) for this.
- print(val): Allows a number or string to be put onto the display buffer at the location set using setCursor(x,y).
- sendBuffer(): Clears the previous pixels on the display and load the new data that was written to the buffer onto the display.
- U8G2_SSD1306_128X64_NONAME_F_SW_I2C displayName(U8G2_R0, A1, A0, U8X8_PIN_NONE) : This line is used to create the display objects. The idea came from an example in the display library. This line specifcally uses I2C with software as defined by "_SW_" and then "A1, A0" indicate the pins that are connected to the displays SDA and SCL.
- U8G2_SSD1306_128X64_NONAME_F_HW_I2C spotTwoDisplay(U8G2_R0, U8X8_PIN_NONE) : This does the same thing as the line above, but because this display is connected to the analog pins that are wired to the SDA and SCL of the MCU, we can used the hardware option, as degined by "_HW_" and then we don't need to pass the analog pins that are connected by the MCU knows what pins are connected to the SDA and SCL hardware.

--------------------------------------------------------------------------------------------------------
--------------------------------------------------------------------------------------------------------

**FreeRTOS Functions (from Arduino_FreeRTOS.h):**
- xSemaphoreCreateMutex(): This function creates a mutual exclusion semaphore to protect critical sections
- xSemaphoreCreateBinary(): This function createa a binary semaphore used for the ISR and task communication.
- xSemaphoreTake(xSemaphore, xBlockTime): This function allows a mutex or binary semaphore to be taken if it's available. If it's not available, the second argument is how long a task will wait to see if the semaphore or mutex becomes available. In our code, we used portMAX_DELAY to make the task wait forever until for the semaphore or mutex to become available. The first argument is the semaphore or mutex you want to take.
- xSemaphoreGive(xSemaphore): This function gives back a semaphore or mutex so another task can take it. The argument passed is the semaphore or mutex you want to give back
- xSemaphoreGiveFromISR(xSemaphore,pxHighPriorityTaskWoken): This function unblocks a task in an ISR by given back a binary semaphore. The first argument is the semaphore that will be given back so that a task can take it and begin execution. We did not use the second argument and just passed NULL because that is what we saw in the interrupt code example in the freeRTOS library.
- vTaskDelay(xTicksToDelay): This function delay a task for a specific amount of time given by the argment and allows the MCU to perform other tasks and operations in the wait time.
- xTaskCreate(): This function is used to create RTOS tasks. It takes in the name of the task when the functinality is written, a name for the task, a stack size, and priority.
- vTaskStartScheduler(): This function begins the FreeRTOS kernel scheduler to allow it to start scheduling the RTOS tasks created with xTaskCreate().
