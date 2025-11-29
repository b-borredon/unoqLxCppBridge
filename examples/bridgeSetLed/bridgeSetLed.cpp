#include <stdio.h>
#include <unistd.h>

#include "Bridge.hpp"

using namespace unoq;
using namespace std;

Bridge br;				// Bridge object instance

/*
 * Print parameter from a QRB bunction
 *
 * @param il: parameter to print (int)
 *
 * return: none
*/
void fromQRB(int il)
{

  printf("iloop = %d\n", il);
}

/*
 * Call MCU sketch remote function set_led_state
 *
 * @param: none
 *
 * return: none
*/
void task1()
{
  string sres;				// Remote function return value
  static bool led_state = true;		// Led state
  static int id = 0;			// Loop counter

  // Toggle led and increment loop index
  led_state = !led_state;
  id++;

  // Call MCU ste_led_state function with loop index
  //br.notify("set_led_state", led_state, id);
  if(br.call("set_led_state", led_state, id)) {
    // Get result
    if(br.getResult(sres)) {
      fprintf(stdout, "call set_led_state: result= %s\n", sres.c_str());
    }
    else {
      fprintf(stdout, "call set_led_state: result= none\n");
    }
  }
  else {
    // Print error
    fprintf(stdout, "set_led_state error:%s\n", br.getErrorMessage());
  }
}

/*
 * Call MCU sketch remote function add
 *
 * @param: none
 *
 * return: none
*/
void task2()
{
  double sum;				// Remote function return value
  float a = 10.25;			// Remote function first parameter
  static int id = 0;			// Loop counter

  // Increment loop index
  id++;
       
  // Call MCU add function that return a + id
  if(br.call("add", a, id)) {
    // Get result
    if(br.getResult(sum)) {
      fprintf(stdout, "call add: result= %f\n", sum);
    }
    else {
      fprintf(stdout, "call set_led_state: result= none\n");
    }
  }
  else {
    // Print error
    fprintf(stdout, "%s\n", br.getErrorMessage());
  }
}

/*
 * Main
 *   - Initialize Bridge
 *   - Call task1 and task2 to call remote functions set_led_state and
 *     add from MCU sketch
 *   - The call in task2 is delayed as too close calls hang MCU sketch and
 *     it must be reloaded
 *
 *   - accept parameter -d | --debug to print messages
 *
 * @params argc: number of parameters (int)
 * #params argv: parameters null terminated list (char **)
 *
 * return: 
*/
int main(int argc, char *argv[])
{
  int i;				// Index

  // Parse command line parameters
  for(i = 1;i < argc;i++) {
     if(strstr(argv[i], "-d") != NULL || strstr(argv[i], "--debug") != NULL) {
       br.setDebug(true);
     }
  }

  // Check initialization
  if(br.getErrorCode()!= Bridge::noError) {
    fprintf(stdout, "%s\n", br.getErrorMessage());
    return(1);
  }

  fprintf(stdout, "Initialized\n");

  // Wait is needed
  usleep(500000);

  // Provide fromQRB function
  if(!br.provide("fromQRB", fromQRB)) {
    fprintf(stdout, "%s\n", br.getErrorMessage());
    return(1);
  }
  else {
    fprintf(stdout,"provide fromQRB\n");
  }

  // Wait is needed
  usleep(500000);

  while(1) {
       task1();
       // Wait 1s
       usleep(1000000);

       task2();
       // Wait 100ms
       usleep(100000);
  }

  return(0);
}
