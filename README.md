##### Linux C++ Bridge class provide access to Arduino UNO Q RPC Bridge server in a C++ application.

- The first version 1.0.0 implement calling MCU sketch provided functions with variable number of parameters from a Linux MPU C++ application.

- This class rely on Arduino UNO Q MsgPack C++ classes and libmsgpack-c to print messages in debug mode. I choose Arduino MsgPack classes as they are easier o use and compilation time is very fast compare to Linux msgpack-c++ ones.

- As RPC Bridge server responses are asynchronous, I use a thread to read them and store the result in a map with message id as key and received data as value. So it is possible to call several MCU functions without mismatch.

- A function allows response retrivial by message id in the map with timeout. Sometimes, there is no response to a call from the Bridge server (timeout)

- Call provided MCU sketch functions too close hang and it must be reloaded.

  

##### How to use this class:

1. Install developpment environment and libmsgpack-c on UNO Q Debian

   ***sudo apt install build-essential libmsgpack-c-dev***

2. Include Bridge.hpp

   ```
   #include "Bridge.hpp"
   ```

   

3. Use namespace unoq

   ```
   using namespace unoq;
   ```

   

4. Create a Bridge class instance

   ```
   Bridge br;
   ```

   

5. Check error code

   ```
   if (br.getErrorCode != Bridge::noError) {
     printf("%s\n", br.getErrorMessage());
     return(1);
   }
   ```

   

6. Notify or call remote function

   ```
   if (br.call("f1",p1, p2)) {
     if (br.getResult(res)) {
       printf("f1 result= %f\n", res);
     }
     else {
       printf("f1 result= none\n");
     }
   }
   else {
     printf("call error: %s\n",
     br.getErrorMessage());
   }
   ```

   

   ##### Public Bridge class methods:

   ```
   /*
    * get error code
    *
    * @param: none
    *
    * @return: error code, 0 if no error (const int)
   */
   const int getErrorCode();
   
   /*
    * get error message
    *
    * @param: none
    *
    * @return: error message, empty if no error (const char *)
   */
   const char *getErrorMes
   
   /*
    * Provide a function to be called from MCU sketch
    *
    * @param name:     function name (char *)
    * @param function: function (F&&)
    *
    * @return: false if error and set error code / message,
    *          true if no error (bool)
   */
   template<typename F>
   bool provide(const char *name, F&& function);
   
   /*
    * Notify (call without response) MCU to call a provided sketch function
    *
    * @param name: function name (char *)
    * @param args: function variable list of parameters (typename... )
    *
    * @return: false if error and set error code / message,
    *          true if no error (bool)
   */
   template<typename... Args>
   bool notify(const char *name, Args... args);
   
   /*
    * Call with response MCU to call a provided sketch function
    *
    * @param name: function name (char *)
    * @param args: function variable list of parameters (typename... )
    *
    * @return: false if error and set error code / message,
    *          true if no error (bool)
   */
   template<typename... Args>
   bool call(const char *name, Args... args);
   
   /*
    * Get called function return value
    *   - returned value could be bool, unit(8, 16, 23, 64), int(8, 16, 23, 64),
          float, double, string (String arduino side)
    *
    * @param res: return value (T&)
    * @param args: function variable list of parameters (typename... Args)
    *
    * @return: false if called function has no return (void) otherwise true
    *          (bool)
   */
   template<typename T>
   bool getResult(T& res);
   bool getResult(string& res);
   
   /*
    * Set debug mode
    *   - Send and received messages and message thread informatins are printed
    *
    * @param dbg: debug mode (bool)
    *
    * @return: none
   */
   void setDebug(bool dbg) {_debug = dbg; };
   
   /*
    * Initialize thread attributes 
    *
    * @param  stack   : stack size int bytes (int)
    * @param  sched   : scheduler typ from 0 to 5 (int)
    * @param  priority: priority (int)
    * @param  attr    : thread attributes structure (pthread_attr_t&)
    *
    * @return: 0 if OK, < 0 if error.
   */
   static int initializeThread(int stack, int sched, int priority,
                               pthread_attr_t& attr);
   
   
   ```

   