#include <Arduino_FreeRTOS.h>
#include <Servo.h>
#include <Wire.h>
#include <U8g2lib.h>

//Displays
U8G2_SSD1306_128X64_NONAME_F_SW_I2C entranceDisplay(U8G2_R0, A1, A0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_SW_I2C spotOneDisplay(U8G2_R0, A3, A2, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C spotTwoDisplay(U8G2_R0, U8X8_PIN_NONE);

//Servo entrance and exit gates
Servo entranceGate;
Servo exitGate;

//Servo Motors
const int entranceGateMotor = 12;
const int exitGateMotor = 11;

//Gate Sensors
const int entranceGateSensor = 0;
const int exitGateSensor = 1;

//Entrance LEDs
const int entranceGreenLED = 4;
const int entranceRedLED = 5;

//Spot Sensors
const int spotOneSensor = 2;
const int spotTwoSensor = 3;

//Spot LEDs
const int spotOneGreenLED = 6;
const int spotOneRedLED = 7;
const int spotTwoGreenLED = 8;
const int spotTwoRedLED = 9;

//Spot Alarm LEDs
const int spotOneAlarmLED=10;
const int spotTwoAlarmLED=13;

// Available Parking Spots
volatile int spotsAvailable = 2;

//Sensor Interrupt semaphores
SemaphoreHandle_t interruptSemaphoreSpotOne;
SemaphoreHandle_t interruptSemaphoreSpotTwo;

//Display semaphores (to prevent multiple displays from writing at the same time)
SemaphoreHandle_t spotsAvailableMutex;
SemaphoreHandle_t displayMutex;

//Sensor Interrupts
void spotOneSensorISR(){
  xSemaphoreGiveFromISR(interruptSemaphoreSpotOne, NULL);
}
void spotTwoSensorISR(){
  xSemaphoreGiveFromISR(interruptSemaphoreSpotTwo, NULL);
}

//---------------------------------------------------------------------
//-----------------Entrance and Exit Gate Functions--------------------
//---------------------------------------------------------------------

//Function called by entrance and exit gate tasks to update the entrance LEDs only when a car enters or leaves garage
void entranceLEDUpdate(){
  if(spotsAvailable<1){
    digitalWrite(entranceGreenLED,LOW);
    digitalWrite(entranceRedLED,HIGH);
  }
  else if(spotsAvailable>0){
    digitalWrite(entranceGreenLED,HIGH);
    digitalWrite(entranceRedLED,LOW);
  }
}

//Function called by entrance and exit gate task to update the entrance display only when a car enters or leaves garage
void entranceDisplayUpdate(){
  xSemaphoreTake(displayMutex,portMAX_DELAY);
  entranceDisplay.clearBuffer();
  entranceDisplay.drawStr(0, 30, "Available Spots:");
  entranceDisplay.setCursor(0,50);
  entranceDisplay.print(spotsAvailable);
  entranceDisplay.sendBuffer();
  xSemaphoreGive(displayMutex);
}

//RTOS task that polls entrance gate sensor and opens the gate and changes spots available count when sensor detects a car. Also calls LED and display update functions
void entranceGateTask(void *pvParameters){
  while(1){
    int sensorState=digitalRead(entranceGateSensor);
    if(spotsAvailable>0){
      if(sensorState==LOW){
        entranceGate.write(105);
        xSemaphoreTake(spotsAvailableMutex,portMAX_DELAY);
        spotsAvailable--;
        xSemaphoreGive(spotsAvailableMutex);
        entranceLEDUpdate();
        entranceDisplayUpdate();
        vTaskDelay(pdMS_TO_TICKS(2000));
        entranceGate.write(15);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

//RTOS task that polls exit gate sensor and opens the gate and changes spots available count when sensor detects a car. Also calls LED and display update functions
void exitGateTask(void *pvParameters){
  while(1){
    int sensorState=digitalRead(exitGateSensor);
    if(spotsAvailable<2){
      if(sensorState==LOW){
        exitGate.write(105);
        xSemaphoreTake(spotsAvailableMutex,portMAX_DELAY);
        spotsAvailable++;
        xSemaphoreGive(spotsAvailableMutex);
        entranceLEDUpdate();
        entranceDisplayUpdate();
        vTaskDelay(pdMS_TO_TICKS(2000));
        exitGate.write(185);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

//---------------------------------------------------------------------
//----------------------Spot One Timer Functions-----------------------
//---------------------------------------------------------------------

//
void spotOneParkingAlarm(){
  while(1){
    digitalWrite(spotOneAlarmLED,HIGH);
    vTaskDelay(pdMS_TO_TICKS(50));
    digitalWrite(spotOneAlarmLED,LOW);
    vTaskDelay(pdMS_TO_TICKS(50));
    if(digitalRead(spotOneSensor)==HIGH){
      break;
    }
  }
}

//
void startSpotOneTimer(){
  int timeLeft=15;
  while(timeLeft>0){
    xSemaphoreTake(displayMutex,portMAX_DELAY);
    spotOneDisplay.clearBuffer();
    spotOneDisplay.drawStr(0,30,"Time Left:");
    spotOneDisplay.setCursor(0,50);
    spotOneDisplay.print(timeLeft);
    spotOneDisplay.sendBuffer();
    xSemaphoreGive(displayMutex);
    timeLeft--;
    vTaskDelay(pdMS_TO_TICKS(1000));
    if(digitalRead(spotOneSensor)==HIGH){
      break;
    }
  }
  if(timeLeft==0){
    xSemaphoreTake(displayMutex,portMAX_DELAY);
    spotOneDisplay.clearBuffer();
    spotOneDisplay.drawStr(0,30,"Time Expired");
    spotOneDisplay.sendBuffer();
    xSemaphoreGive(displayMutex);
    spotOneParkingAlarm();
  }
}

//
void endSpotOneTimer(){
  xSemaphoreTake(displayMutex,portMAX_DELAY);
  spotOneDisplay.clearBuffer();
  spotOneDisplay.drawStr(0,30,"Spot 1 Available");
  spotOneDisplay.sendBuffer();
  xSemaphoreGive(displayMutex);
  digitalWrite(spotOneAlarmLED,LOW);
}

//---------------------------------------------------------------------
//----------------------Spot Two Timer Functions-----------------------
//---------------------------------------------------------------------

//
void spotTwoParkingAlarm(){
  while(1){
    digitalWrite(spotTwoAlarmLED,HIGH);
    vTaskDelay(pdMS_TO_TICKS(50));
    digitalWrite(spotTwoAlarmLED,LOW);
    vTaskDelay(pdMS_TO_TICKS(50));
    if(digitalRead(spotTwoSensor)==HIGH){
      break;
    }
  }
}

//
void startSpotTwoTimer(){
  int timeLeft=15;
  while(timeLeft>0){
    xSemaphoreTake(displayMutex,portMAX_DELAY);
    spotTwoDisplay.clearBuffer();
    spotTwoDisplay.drawStr(0,30,"Time Left:");
    spotTwoDisplay.setCursor(0,50);
    spotTwoDisplay.print(timeLeft);
    spotTwoDisplay.sendBuffer();
    xSemaphoreGive(displayMutex);
    timeLeft--;
    vTaskDelay(pdMS_TO_TICKS(1000));
    if(digitalRead(spotTwoSensor)==HIGH){
      break;
    }
  }
  if(timeLeft==0){
    xSemaphoreTake(displayMutex,portMAX_DELAY);
    spotTwoDisplay.clearBuffer();
    spotTwoDisplay.drawStr(0,30,"Time Expired");
    spotTwoDisplay.sendBuffer();
    xSemaphoreGive(displayMutex);
    spotTwoParkingAlarm();
  }
}

void endSpotTwoTimer(){
  xSemaphoreTake(displayMutex,portMAX_DELAY);
  spotTwoDisplay.clearBuffer();
  spotTwoDisplay.drawStr(0,30,"Spot 2 Available");
  spotTwoDisplay.sendBuffer();
  xSemaphoreGive(displayMutex);
  digitalWrite(spotTwoAlarmLED,LOW);
}

//---------------------------------------------------------------------
//--------------------------Spot Sensor Tasks--------------------------
//---------------------------------------------------------------------

void spotOneSensorTask(void *pvParameters){
  while(1){ 
    if(xSemaphoreTake(interruptSemaphoreSpotOne,portMAX_DELAY)==pdPASS){
      if(digitalRead(spotOneSensor)==LOW){
        digitalWrite(spotOneGreenLED,LOW);
        digitalWrite(spotOneRedLED,HIGH);
        startSpotOneTimer();
      }
      else if(digitalRead(spotOneSensor)==HIGH){
        digitalWrite(spotOneGreenLED,HIGH);
        digitalWrite(spotOneRedLED,LOW);
        endSpotOneTimer();
      }
    }
  }
}


void spotTwoSensorTask(void *pvParameters){
  while(1){ 
    if(xSemaphoreTake(interruptSemaphoreSpotTwo,portMAX_DELAY)==pdPASS){
      if(digitalRead(spotTwoSensor)==LOW){
        digitalWrite(spotTwoGreenLED,LOW);
        digitalWrite(spotTwoRedLED,HIGH);
        startSpotTwoTimer();
      }
      else if(digitalRead(spotTwoSensor)==HIGH){
        digitalWrite(spotTwoGreenLED,HIGH);
        digitalWrite(spotTwoRedLED,LOW);
        endSpotTwoTimer();
      }
    }
  }
}


//---------------------------------------------------------------------
//------------------------------Setup----------------------------------
//---------------------------------------------------------------------

void setup() {
  //Setting up the spot alarm LEDs and setting their intial states
  pinMode(spotOneAlarmLED,OUTPUT);
  pinMode(spotTwoAlarmLED,OUTPUT);

  digitalWrite(spotOneAlarmLED,LOW);
  digitalWrite(spotTwoAlarmLED,LOW);
  //----------------------------------------------------------------------------------

  //Setting up the entrance and exit gate sensors
  pinMode(entranceGateSensor,INPUT_PULLUP);
  pinMode(exitGateSensor,INPUT_PULLUP);
  //----------------------------------------------------------------------------------

  //Setting up the entrance and exit servo gates and setting them to their intial positions
  entranceGate.attach(entranceGateMotor);
  entranceGate.write(15);
  
  exitGate.attach(exitGateMotor);
  exitGate.write(185);
  //----------------------------------------------------------------------------------

  //Setting up the spot sensors
  pinMode(spotOneSensor,INPUT_PULLUP);
  pinMode(spotTwoSensor,INPUT_PULLUP);
  //----------------------------------------------------------------------------------

  //Setting up the spot LEDs and setting their intial states
  pinMode(spotOneGreenLED,OUTPUT);
  pinMode(spotOneRedLED,OUTPUT);
  digitalWrite(spotOneGreenLED,HIGH);
  digitalWrite(spotOneRedLED,LOW);

  pinMode(spotTwoGreenLED,OUTPUT);
  pinMode(spotTwoRedLED,OUTPUT);
  digitalWrite(spotTwoGreenLED,HIGH);
  digitalWrite(spotTwoRedLED,LOW);
  //----------------------------------------------------------------------------------

  //Setting up the entrance LEDs and setting their intial states
  pinMode(entranceGreenLED,OUTPUT);
  pinMode(entranceRedLED,OUTPUT);
  digitalWrite(entranceGreenLED,HIGH);
  digitalWrite(entranceRedLED,LOW);
  //----------------------------------------------------------------------------------

  //Setting up the display addresses, fonts, and clearing the write buffer
  entranceDisplay.setI2CAddress(0x3C *2);
  spotOneDisplay.setI2CAddress(0x3C *2);
  spotTwoDisplay.setI2CAddress(0x3C *2);

  entranceDisplay.begin();
  spotOneDisplay.begin();
  spotTwoDisplay.begin();

  entranceDisplay.clearBuffer();
  spotOneDisplay.clearBuffer();
  spotTwoDisplay.clearBuffer();

  entranceDisplay.setFont(u8g2_font_6x12_tf);
  spotOneDisplay.setFont(u8g2_font_6x12_tf);
  spotTwoDisplay.setFont(u8g2_font_6x12_tf);
  //----------------------------------------------------------------------------------

  //Setting the inital states for each display
  entranceDisplay.clearBuffer();
  entranceDisplay.drawStr(0, 30, "Available Spots:");
  entranceDisplay.setCursor(0,50);
  entranceDisplay.print(spotsAvailable);
  entranceDisplay.sendBuffer();

  spotOneDisplay.clearBuffer();
  spotOneDisplay.drawStr(0,30,"Spot 1 Available");
  spotOneDisplay.sendBuffer();

  spotTwoDisplay.clearBuffer();
  spotTwoDisplay.drawStr(0,30,"Spot 2 Available");
  spotTwoDisplay.sendBuffer();
  //----------------------------------------------------------------------------------

  //Creating mutexes for spot sensors and displays
  spotsAvailableMutex=xSemaphoreCreateMutex();
  displayMutex=xSemaphoreCreateMutex();
  //----------------------------------------------------------------------------------

  //Attaching the interrups to the sensor
  interruptSemaphoreSpotOne=xSemaphoreCreateBinary();
  if(interruptSemaphoreSpotOne!=NULL){
    attachInterrupt(digitalPinToInterrupt(spotOneSensor),spotOneSensorISR,CHANGE);
  }
  interruptSemaphoreSpotTwo=xSemaphoreCreateBinary();
  if(interruptSemaphoreSpotTwo!=NULL){
    attachInterrupt(digitalPinToInterrupt(spotTwoSensor),spotTwoSensorISR,CHANGE);
  }
  //----------------------------------------------------------------------------------

  //Create the RTOS tasks and assigning priorities
  xTaskCreate(entranceGateTask, "ENTRANCE_GATE_TASK", 300, NULL, 2, NULL);
  xTaskCreate(exitGateTask, "EXIT_GATE_TASK", 300, NULL, 3, NULL);
  xTaskCreate(spotOneSensorTask,"SPOT_ONE_SENSOR_TASK",300, NULL, 1, NULL);
  xTaskCreate(spotTwoSensorTask,"SPOT_TWO_SENSOR_TASK",300, NULL, 1, NULL);
  //----------------------------------------------------------------------------------

  //Starting RTOS task schedular
  vTaskStartScheduler();
  
}

void loop() {
}
