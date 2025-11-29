#include <stdio.h>
#include <unistd.h>

#include "Bridge.hpp"

using namespace unoq;
using namespace std;

Bridge br;				// Bridge object instance
pthread_t task1Thread;			// Task1 thread id
pthread_t task2Thread;			// Task2 thread id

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
 * @param data: user data (void *)
 *
 * return: void *
*/
void *task1(void *data)
{
  sched_param param;			// Thread scheduling parameters
  int32_t policy;			// Thread scheduling policy
  int32_t priority;			// Thread priority
  string sres;				// Remote function return value
  static bool led_state = true;		// Led state
  static int id = 0;			// Loop counter

  // Thread informations
  pthread_getschedparam(pthread_self(), &policy, &param);
  priority = param.sched_priority;
  fprintf(stdout, " Task1 thread: priority %d %s\n",
		  priority,
		  schedName[policy]);

  // Thread loop
  while(1) {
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

       // Wait 1s
       usleep(1000000);
  } 

  return(NULL);
}

/*
 * Call MCU sketch remote function add
 *
 * @param data: user data (void *)
 *
 * return: void *
*/
void *task2(void *data)
{
  sched_param param;			// Thread scheduling parameters
  int32_t policy;			// Thread scheduling policy
  int32_t priority;			// Thread priority
  double sum;				// Remote function return value
  float a = 10.25;			// Remote function first parameter
  static int id = 0;			// Loop counter

  // Thread informations
  pthread_getschedparam(pthread_self(), &policy, &param);
  priority = param.sched_priority;
  fprintf(stdout, " Task2 thread: priority %d %s\n",
		  priority,
		  schedName[policy]);

  // Thread loop
  while(1) {

       // Wait 300ms
       usleep(300000);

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

  return(NULL);
}

/*
 * Main: 
 *   - Initialize Bridge
 *   - Create and run two threads that call a remote MCU sketch function
 *   - The call in the second thread is delayed as too close calls hang MCU
 *     sketch and it must be reloaded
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
  int ret;				// Return value
  int i;				// Index
  pthread_attr_t attr1;			// Task1 thread attributes
  pthread_attr_t attr2;			// Task2 thread attributes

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

  // Initialize thread task1 attributes
  Bridge::initializeThread(PTHREAD_STACK_MIN, SCHED_OTHER, 10, attr1);

  // Initialize thread task2 attributes
  Bridge::initializeThread(PTHREAD_STACK_MIN, SCHED_OTHER, 11, attr2);

  // Start thread taks1
  ret = pthread_create(&task1Thread, &attr1, task1, NULL);
  if(ret < 0) {
    fprintf(stdout, "Create thread task1 error: %s\n", strerror(errno));
    return(ret);
  }

  // Start thread taks2
  ret = pthread_create(&task2Thread, &attr2, task2, NULL);
  if(ret < 0) {
    fprintf(stdout, "Create thread task2 error: %s\n", strerror(errno));
    return(ret);
  }

  // Join thread task1
  ret = pthread_join(task1Thread, NULL);
  if(ret < 0) {
    fprintf(stdout, "Join thread task1 error: %s\n", strerror(errno));
    return(ret);
  }

  // Join thread task2
  ret = pthread_join(task2Thread, NULL);
  if(ret < 0) {
    fprintf(stdout, "Join thread task2 error: %s\n", strerror(errno));
    return(ret);
  }

  return(0);
}
