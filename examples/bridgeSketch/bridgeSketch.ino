// SPDX-FileCopyrightText: Copyright (C) 2025 ARDUINO SA <http://www.arduino.cc>
//
// SPDX-License-Identifier: MPL-2.0

// Includes
#include <Arduino.h>
#include <zephyr/kernel.h>
#include <Arduino_RouterBridge.h>

// Defines
#define ON LOW
#define OFF HIGH

// Globals
static uint32_t iloop = 0;                     // Loop index
static k_tid_t task1ID;                       // Thread task1 ID
static struct k_thread task1Thread;           // Thread task1 structure
static k_tid_t task2ID;                       // Thread task2 ID
static struct k_thread task2Thread;           // Thread task2 structure
static char buffer[128];                      // Buffer

K_THREAD_STACK_DEFINE(task1Stack, 1024);      // Thread task1 stack
K_THREAD_STACK_DEFINE(task2Stack, 512);       // Thread task2 stack

/*
 * waitQRB: wait QRB Python is ready for RPC
 *
 * @param: none
 *
 * @return: none
*/
void waitQRB(void)
{
  int r = 0;                                  // Result

  // Wait QRB ready
  while(1) {
       if(Bridge.call("QRBready").result(r) && r == 999) {
         break;
       }
       k_msleep(100);
  }
}

/*
 * task1: increment loop counter at 1Hz and call Python QRB "fromQRB" function.
 *
 * @param p1: first parameter (void *)
 * @param p2: second parameter (void *)
 * @param p3: third parameter (void *)
 *
 * @return: none
*/
void task1(void *p1, void *p2, void *p3) 
{
  int r = 0;                                  // Result
  int p = 0;                                  // Thread priority

  p = k_thread_priority_get(task1ID);         // Get thread priority  
  sprintf(buffer, "Thread task1 priority %d", p);
  Serial.println(buffer);
  
  while(1) {

       //Bridge.call("fromQRB", iloop);        // Call fromQRB function with loop counter value

       k_msleep(5000);                       // Sleep 1s
  }
}

/*
 * task2: blink user 2 red led at 1 Hz
 *
 * @param p1: first parameter (void *)
 * @param p2: second parameter (void *)
 * @param p3: third parameter (void *)
 *
 * @return: none
*/
void task2(void *p1, void *p2, void *p3) 
{
  int p = 0;                                 // Thread priority

  p = k_thread_priority_get(task2ID);        // Get thread priority  
  sprintf(buffer, "Thread task2 priority %d", p);
  Serial.println(buffer);  
  
  while(1) {
       // Toggle user 2 red led
       digitalWrite(LED4_R, !digitalRead(LED4_R));

       k_msleep(500);                         // Sleep 500ms
  }
}

/*
 * setup: initialize application.
 *
 * @param: none
 *
 * @return: none
*/
void setup() 
{
  // Initialize Bridge
  Bridge.begin();

   // Initialize serial
  Serial.begin(115200);

  // Initialize monitor
  //Monitor.begin();

  // Set user led 1 green command as output
  pinMode(LED3_G, OUTPUT);
  digitalWrite(LED3_G, OFF);

  // Set user led 2 red command as output
  pinMode(LED4_R, OUTPUT);
  digitalWrite(LED4_R, OFF);

  // Bridge provide functions
  Bridge.provide("set_led_state", set_led_state);
  Bridge.provide("add", add);

  // Wiat QRB Python is ready for RPC
  //waitQRB();

  // Create thread 1 (task1)
  task1ID = k_thread_create(&task1Thread, task1Stack, 1024, task1, 0, 0, 0, 7, 0, K_NO_WAIT);

  // Create thread 2 (task2)
  task2ID = k_thread_create(&task2Thread, task2Stack, 512, task2, 0, 0, 0, 6, 0, K_NO_WAIT);
}

/*
 * loop: main loop (do nothing)
 *
 * @param: none
 *
 * @return: none
*/
void loop() 
{

}

/*
 * set_led_state: blink user 1 green led.
 *
 * @param state: led state (bool)
 *
 * @return: loop index;
*/
String set_led_state(bool state, int id) 
{
    
    iloop++;                              // Increment loop counter

    Serial.print("set_led_state was called ");
    Serial.print(state);
    Serial.print(" id=");
    Serial.println(id);

    // LOW state means LED is ON
    digitalWrite(LED3_G, state ? LOW : HIGH);

    return(String(iloop));
}

/*
 * add: add two parameters and return result.
 *
 * @param a: parameter 1 (float)
 * @param b: parameter 2 (int)
 *
 * @return: a + b;
*/
float add(float a, int b) 
{
    

    return(a + b);
}