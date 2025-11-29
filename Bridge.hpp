#ifndef __BRIDGE_H__
#define __BRIDGE_H__

/******************************************************************************
* Bridge.hpp
*
* Linux C++ Bridge class to use Arduino UNO Q RPC Bridge in a C++ application.
* This class use Arduino UNO Q MsgPack C++ classes and libmsgpack-c to print
* messages in debug mode.
*
* COPYRIGHT (c) 2025 Bernard Borredon: borredon.bernard@gmail.com
*
* License: MIT
*
* Version 1.0.0
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <pthread.h>
#include <sched.h>
#include <MsgPack.h>
#include <msgpack.h>
#include <string>
#include <map>
#include <typeinfo>

namespace unoq {

#define REQUEST_SIZE               4	// Request MSG size
#define RESPONSE_SIZE              4	// Response MSG size
#define NOTIFY_SIZE                3	// Notify MSG size
#define CALL_MSG                   0	// Call MSG id
#define RESPONSE_MSG               1	// Resonse MSG id
#define NOTIFY_MSG                 2	// Notify MSG id
#define BIND_METHOD     "$/register"	// Provide method
#define BRIDGE_MSG_SIZE		 512	// Bridge error string size
#define RCV_BUF_SIZE		 128	// Receive buffer size

using namespace std;

// Schedule types names
static const char *schedName[5] = {
				    "SCHED_OTHER",
				    "SCHED_FIFO",
				    "SCHED_RR",
				    "SCHED_BATCH",
				    "SCHED_IDLE"
				   };

class Bridge {
  public:
    // Error codes
    enum errorCodesEn {
	    noError = 0,
	    unpackerFeedError = -100,
            unpackerDeserializeError = -101,
	    callError = -190,
	    notInitialized = -200,
    };

    /*
     * Class constructor
     *   - Initialize private parameters
     *
     * @param: none
     *
     * @return: none
    */
    Bridge();

    /*
     * Class destructor
     *   - Close Bridge server connection if needed
     *
     * @param: none
     *
     * @return: none
    */
    ~Bridge();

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
    const char *getErrorMessage();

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
     *  - returned value could be bool, unit(8, 16, 32, 64), int(8, 16, 32, 64),
     *    float, double, string (String arduino side)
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
     *   - Send and received messages are printed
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
    static int initializeThread(int stack, int sched, int priority, pthread_attr_t& attr);

  protected:

  private:
    // Remote function return value response type enumeration
    enum resTypeEn {
	             resTypeNil=1,
	             resTypeBool = 2,
		     resTypeInt = 3,
		     resTypeFloat = 4,
                     resTypeString = 5
    };

    // Message structure
    struct msgStr {
      uint8_t rcvBuf[RCV_BUF_SIZE];
      uint8_t size;
    };

    // Remote function return value structure
    struct resultStr {
	    bool bres;
	    int64_t ires;
	    double dres;
	    string sres;
	    resTypeEn type;
    };

    int _sock;					// Socket
    int _errorCode;				// Error code
    // Bridge unix socket point
    const char *_path = "/var/run/arduino-router.sock";
    uint32_t _msg_id;				// Message id
    bool _initialized;				// Initialized flag
    bool _debug;				// Debug mode
    resultStr _res;				// Remote function result
    char _errorMessage[BRIDGE_MSG_SIZE];	// Error message
    msgStr _msg;				// Received message
    std::map<uint32_t, msgStr> _msgList;	// Message list
    pthread_t _messageThread;			// Message thread id
    pthread_mutex_t _messageThreadMtx;		// Message Thread mutex

    /*
     * Get message from the map according to id
     *
     * @param id: message id (uint32_t)
     * @param m:  message value (msgStr&)
     *
     * @return: false if timeout, otherwise true (bool)
    */
    bool getMessage(uint32_t id, msgStr& m);

    /*
     * Thread messageThread function
     *   - Read message from Bridge server
     *   - Add them in a map with msg_id key and red data value
     *
     * @param data: usr data (void *)
     *
     * @return: void *
    */
    static void *readMessageTsk(void *data);

    /*
     * Get next message id
     *
     * @param id: current message id (uint32_t)
     *
     * @return: next message id (uint32_t)
    */
    uint32_t nextMsgId(uint32_t id);


    /*
     * Initialize and connect to Bridge server with unix socket
     *   - Start message thread
     *
     * @param: none
     *
     * @return: false if error, otherwise true (bool)
    */
    bool init();

    /*
     * Close unix socket
     *
     * @param: none
     *
     * @return: none
    */
    void close();

    /*
     * Print message
     *
     * @param title: title, could be function name (const char *)
     * @param msg:   message (const char *)
     * @param mslLen: message length (int)
     *
     * @return: none
    */
    void printMessage(const char *title, const char *msg, int msgLen);
};

using namespace std;

/*
 * Class constructor
 *   - Initialize private parameters
 *
 * @param: none
 *
 * @return: none
*/
Bridge::Bridge()
{
  
  // Initialize private parameters
  _errorCode = noError;
  _errorMessage[0] = 0;
  _msg_id = 1;
  _initialized = false;
  _debug = false;
  _res.type = resTypeNil;
  pthread_mutex_init(&_messageThreadMtx, NULL);

  // Initialize unix socket, connect to the Bridge server and start message
  // thread 
  init();
}

/*
 * Class destructor
 *   - Close Bridge server connection if needed
 *
 * @param: none
 *
 * @return: none
*/
Bridge::~Bridge()
{

  // If initialized, close unix socket
  if(_initialized) {
    close();
  }
}

/*
 * get error code
 *
 * @param: none
 *
 * @return: error code, 0 if no error (const int)
*/
const int Bridge::getErrorCode()
{

  // Return error code
  return((const int) _errorCode);
}

/*
 * get error message
 *
 * @param: none
 *
 * @return: error message, empty if no error (const char *)
*/
const char *Bridge::getErrorMessage()
{
  
  // Return error message
  return((const char *) _errorMessage);
}

/*
 * Provide a function to be called from MCU sketck
 *
 * @param name:     function name (char *)
 * @param function: function (F&&)
 *
 * @return: false if error and set error code / message,
 *          true if no error (bool)
*/
template<typename F>
bool Bridge::provide(const char *name, F&& function)
{
  int cr;				// Error code
  MsgPack::Packer packer;		// MsgPack packer object
  const uint8_t *pt;			// Data pointer
  msgStr m;				// Message data

  // Error initialization
  _errorCode = noError;
  _errorMessage[0] = 0;

  // Check if initialized
  if(!_initialized) {
    _errorCode =notInitialized;
    return(false);
  }

  // Packer initialization
  packer.clear();
  MsgPack::arr_size_t call_size(REQUEST_SIZE);

  // Message: [REQUEST, _msg_id, BIND_METHOD, [function name]]
  // Pack message type, id and BIND_METHOD
  packer.serialize(call_size, CALL_MSG, _msg_id, BIND_METHOD);

  // Pack function name
  MsgPack::arr_size_t arg_size(1);
  packer.serialize(arg_size, name);
  pt = reinterpret_cast<const uint8_t*>(packer.data());

  // Print message
  if(_debug) {
    printMessage("provide send   : ", (const char *)pt, packer.size());
  }

  // Send request
  cr = write(_sock, pt, packer.size());
  if(cr != packer.size()) {
    _errorCode = errno;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "provide: failed to send data to server: %s", strerror(errno));
    return(false);
  }

  // Get response
  if(!getMessage(_msg_id, m)) {
    return(false);
  }
  cr = m.size;

  // Print response
  if(_debug) {
    printMessage("provide receive: ",
		 reinterpret_cast<const char*>(m.rcvBuf), cr);
  }
  
  // Analyze response
  // [RESPONSE, _msg_id, nil, result]
  MsgPack::Unpacker unpacker;
  unpacker.clear();

  // Feed unpacker
  if(!unpacker.feed(reinterpret_cast<const uint8_t *>(m.rcvBuf), cr)) {
    _errorCode = unpackerFeedError;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "provide: unpack feed error");
    return(false);
  }

  // Deserialize type, id, nil and result
  MsgPack::arr_size_t resp_size;
  int resp_type;
  uint32_t resp_id;
  bool result;
  MsgPack::object::nil_t nil;

  if(!unpacker.deserialize(resp_size, resp_type, resp_id, nil, result)) {
    _errorCode = unpackerDeserializeError;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "provide: unpack deserialize error");
    return(false);
  }

  // Increment _msg_id
  _msg_id = nextMsgId(_msg_id);

  if(result) {
    return(true);
  }
  else {
    return(false);
  }
}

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
bool Bridge::notify(const char *name, Args... args)
{
  int cr;				// return code
  int msg_type;				// Message type
  MsgPack::Packer packer;		// MsgPack packer object
  const uint8_t *pt;			// Data pointer

  // Error initialization
  _errorCode = noError;
  _errorMessage[0] = 0;

  // Check if initialized
  if(!_initialized) {
    _errorCode = notInitialized;
    return(false);
  }

  // Packer initialization
  packer.clear();
  MsgPack::arr_size_t call_size(NOTIFY_SIZE);

  // Message: [NOTIFY, function, [function parameters list]]
  // Pack message type and method
  packer.serialize(call_size, NOTIFY_MSG, name);

  // Pack method parameters
  MsgPack::arr_size_t arg_size(sizeof...(args));
  packer.serialize(arg_size, std::forward<Args>(args)...);

  pt = reinterpret_cast<const uint8_t*>(packer.data());

  // Print message
  if(_debug) {
    printMessage("notify send   : ", (const char *)pt, packer.size());
  }

  // Send request
  cr = write(_sock, pt, packer.size());
  if(cr != packer.size()) {
    _errorCode = errno;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "notify: failed to send data to server: %s", strerror(errno));
    return(false);
  }

  return(true);
}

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
bool Bridge::call(const char *name, Args... args)
{
  bool ret = true;			// Return state
  int cr;				// return code
  MsgPack::Packer packer;		// MsgPack packer object
  const uint8_t *pt;			// Data pointer
  msgStr m;				// Message data

  // Error initialization
  _errorCode = noError;
  _errorMessage[0] = 0;

  // Check if initialized
  if(!_initialized) {
    _errorCode = notInitialized;
    return(false);
  }

  // Packer initialization
  packer.clear();
  MsgPack::arr_size_t call_size(REQUEST_SIZE);
  
  // Message: [REQUEST, _msg_id, function, [function parameters list]]
  // Pack message type and method
  packer.serialize(call_size, CALL_MSG, _msg_id, name);

  // Pack method parameters
  MsgPack::arr_size_t arg_size(sizeof...(args));
  packer.serialize(arg_size, std::forward<Args>(args)...);

  pt = reinterpret_cast<const uint8_t*>(packer.data());

  // Print message
  if(_debug) {
    printMessage("call send   : ", (const char *)pt, packer.size());
  }

  // Send request
  cr = write(_sock, pt, packer.size());
  if(cr != packer.size()) {
    _errorCode = errno;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "call: failed to send data to server: %s", strerror(errno));
    return(false);
  }
   
  // Get response
  if(!getMessage(_msg_id, m)) {
    return(false);
  }
  cr = m.size;

  // Print message
  if(_debug) {
    printMessage("call receive: ",
		 reinterpret_cast<const char *>(m.rcvBuf), cr);
  }

  // Analyze response
  // [RESPONSE, _msg_id, nil, result] if OK
  // [RESPONSE, _msg_id, [REQUEST, error message], nil] if NOK
  MsgPack::Unpacker unpacker;
  unpacker.clear();

  // Feed unpacker
  if(!unpacker.feed(reinterpret_cast<const uint8_t *>(m.rcvBuf), cr)) {
    _errorCode = unpackerFeedError;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "call: unpack feed error");
    return(false);
  }

  // Deserialize type and id
  MsgPack::arr_size_t resp_size;
  int resp_type;
  uint32_t resp_id;

  if(!unpacker.deserialize(resp_size, resp_type, resp_id)) {
    _errorCode = unpackerDeserializeError;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "call: unpack deserialize error");
    return(false);
  }

  // Increment _msg_id
  _msg_id = nextMsgId(_msg_id);

  // Check status
  MsgPack::arr_size_t res_size;
  MsgPack::str_t msg;
  MsgPack::object::nil_t nil;
  int id;

  if(unpacker.unpackable(nil)) {
    if(!unpacker.deserialize(nil)) {
      _errorCode = unpackerDeserializeError;
      snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
               "call: nil not parsable");
      return(false);
    }
  }
  else {
    if(!unpacker.deserialize(res_size, id, msg)) {
      _errorCode = unpackerDeserializeError;
      snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
               "call: res_size not parsable");
      return(false);
    }
    else {
      _errorCode = callError;
      snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
               "call: %s", msg.c_str());
      return(false);
    }
  }

  ret = true;

  // Get return value according his type
  if(unpacker.unpackable(nil)) {
    if(unpacker.deserialize(nil)) {
       _res.type = resTypeNil;
    }
  }
  else if(unpacker.unpackable(_res.bres)) {
         if(unpacker.deserialize(_res.bres)) {
            _res.type = resTypeBool;
         }
  }
  else if(unpacker.unpackable(_res.ires)) {
         if(unpacker.deserialize(_res.ires)) {
            _res.type = resTypeInt;
         }
  }
  else if(unpacker.unpackable(_res.dres)) {
         if(unpacker.deserialize(_res.dres)) {
            _res.type = resTypeFloat;
         }
  }
  else if(unpacker.unpackable(msg)) {
         if(unpacker.deserialize(msg)) {
            _res.type = resTypeString;
	    _res.sres = msg;
         }
  }
  else {
    _errorCode = callError;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "call: result not parsable");
    ret = false;
  }

  return(ret);
}

/*
 * Get called function return value
 *   - returned value could be bool, uint(8, 16, 32, 64), int(8, 16, 32, 64),
 *     float, double, string (String arduino side)
 *
 * @param res: return value (T&)
 * @param args: function variable list of parameters (typename... Args)
 *
 * @return: false if called function has no return (void) otherwise true
 *          (bool)
*/
template<typename T>
bool Bridge::getResult(T& res)
{

  // Return value according his type
  if(_res.type == resTypeNil) {
    return(false);
  }

  switch(_res.type) {
	case resTypeBool:
	   res = _res.bres;
	   break;
	case resTypeInt:
	   if(typeid(res) == typeid(int64_t)) {
	     res = _res.ires;
	   }
	   else if(typeid(res) == typeid(int32_t)) {
	          res = (int32_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(int16_t)) {
	          res = (int16_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(int8_t)) {
	          res = (int8_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(uint64_t)) {
	     res = (uint64_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(uint32_t)) {
	          res = (uint32_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(uint16_t)) {
	          res = (uint16_t)_res.ires;
	   }
	   else if(typeid(res) == typeid(uint8_t)) {
	          res = (uint8_t)_res.ires;
	   }
	   break;
	case resTypeFloat:
	   if(typeid(res) == typeid(float)) {
	     res = (float)_res.dres;
	   }
	   else {
	     res = _res.dres;
	   }
	   break;
  }

  return(true);
}

bool Bridge::getResult(string& res)
{

  // Return value according his type
  if(_res.type == resTypeNil) {
    return(false);
  }

  if(_res.type == resTypeString) {
    res = _res.sres;
  }

  return(true);
}

/*
 * Get message from the map according to id
 *
 * @param id: message id (uint32_t)
 * @param m:  message value (msgStr&)
 *
 * @return: false if timeout, otherwise true (bool)
*/
bool Bridge::getMessage(uint32_t id, msgStr& m)
{
  int count = 0;			// timeout counter

  // Find message in map with timeout
  while(1) {
       // Lock message thread mutex
       pthread_mutex_lock(&_messageThreadMtx);

       auto it = _msgList.find(id);

       // If found, update str, remove entry and return
       if(it != _msgList.end()) {
	 m = it->second;
	 _msgList.erase(id);

         // Unlock message thread mutex
         pthread_mutex_unlock(&_messageThreadMtx);

	 break;
       }
       // Unlock message thread mutex
       pthread_mutex_unlock(&_messageThreadMtx);

       // Wait 20ms
       usleep(20000);

       // Check timeout 4000ms
       if(count >= 200) {
         _errorCode = -120;
         snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
                  "getMessage: timeout, msg_id not found");
	 return(false);
       }
       count++;
  }

  return(true);
}

/*
 * Thread messageThread function
 *   - Read message from Bridge server
 *   - Add them in a map with msg_id key and red data value
 *
 * @param data: usr data (void *)
 *
 * @return: void *
*/
void *Bridge::readMessageTsk(void *data)
{
  int cr;				// return code
  sched_param param;			// Thread scheduling parameters
  int32_t policy;			// Thread scheduling policy
  int32_t priority;			// Thread priority

  // Class pointer
  Bridge* mt = reinterpret_cast<Bridge*>(data);

  // Thread informations
  pthread_getschedparam(pthread_self(), &policy, &param);
  priority = param.sched_priority;
  if(mt->_debug) {
    fprintf(stdout," readMessage thread: priority %d %s\n",
		   priority,
		   schedName[policy]);
  }

  // Thread loop
  while(1) {
       // Read response
       cr = read(mt->_sock, reinterpret_cast<void*>(mt->_msg.rcvBuf),
		 RCV_BUF_SIZE - 1);
       if(cr <= 0) {
	 continue;
       }
       mt->_msg.size = cr;

       // Print message
       /*
       if(mt->_debug) {
         mt->printMessage("readMessageTsk: ",
			  reinterpret_cast<const char *>(mt->_msg.rcvBuf), cr);
       }
       */

       // Analyze response
       // [RESPONSE, _msg_id, nil, result] if OK
       // [RESPONSE, _msg_id, [REQUEST, error message], nil] if NOK
       MsgPack::Unpacker unpacker;
       unpacker.clear();

       // Feed unpacker
       if(!unpacker.feed(reinterpret_cast<const uint8_t *>(mt->_msg.rcvBuf), cr)) {
	 continue;
       }

       // Deserialize type and id
       MsgPack::arr_size_t resp_size;
       int resp_type;
       uint32_t resp_id;

       // Lock message thread mutex
       pthread_mutex_lock(&mt->_messageThreadMtx);

       if(unpacker.deserialize(resp_size, resp_type, resp_id)) {
         mt->_msgList.insert(std::make_pair(resp_id, mt->_msg));
       }

       // Unlock message thread mutex
       pthread_mutex_unlock(&mt->_messageThreadMtx);

       sched_yield();
  }

  return(NULL);
}

/*
 * Get next message id
 *
 * @param id: current message id (uint32_t)
 *
 * @return: next message id (uint32_t)
*/
uint32_t Bridge::nextMsgId(uint32_t id)
{

  // Increment message id
  return((id + 1) % 4294967296);
}

/*
 * Initialize thread attributes. 
 *
 * @param  stack   : stack size int bytes (int)
 * @param  sched   : scheduler typ from 0 to 5 (int)
 * @param  priority: priority (int)
 * @param  attr    : thread attributes structure (pthread_attr_t&)
 *
 * @return: 0 if OK, < 0 if error.
*/
int Bridge::initializeThread(int stack, int sched, int priority, pthread_attr_t& attr)
{
  struct sched_param param;
  int ret;

  // Initialize thread attributes with default values
  ret = pthread_attr_init(&attr);
  if(ret) {
    return(-1);
  }
 
  // Set stack size in bytes
  ret = pthread_attr_setstacksize(&attr, stack);
  if(ret) {
    return(-2);
  }
 
  // Set scheduler type and thread priority 
  ret = pthread_attr_setschedpolicy(&attr, sched);
  if(ret) {
    return(-3);
  }

  param.sched_priority = priority;
  ret = pthread_attr_setschedparam(&attr, &param);
  if(ret) {
    return(-4);
  }

  // Apply thread attributes
  ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
  if(ret) {
    return(-5);
  }

  return(0);
}

/*
 * Initialize and connect to Bridge server with unix socket
 *
 * @param: none
 *
 * @return: false if error, otherwise true (bool)
*/
bool Bridge::init()
{
  bool ret = true;
  int cr;
  struct sockaddr_un addr;
  pthread_attr_t attr;
  const uint32_t pthread_stack_size = 2 * 1024 * 1024;

  _errorCode = 0;
  _errorMessage[0] = 0;

  // Create unix stream socket
  _sock = socket(AF_UNIX, SOCK_STREAM, 0);
  if(_sock == -1) {
    _errorCode = errno;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
	     "bridgeInit: failed to create socket: %s", strerror(errno));
    return(false);
  }

  // Initialize unix socket address
  memset(&addr, 0, sizeof(struct sockaddr_un));
  addr.sun_family = AF_UNIX;
  strcpy(addr.sun_path, _path);

  // Connect to the server
  cr = connect(_sock, (struct sockaddr *)&addr, sizeof(addr));
  if(cr == -1) {
    _errorCode = errno;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "bridgeInit: failed to connect to server: %s", strerror(errno));
    return(false);
  }

  // Initialize thread attributes
  cr = initializeThread(pthread_stack_size, SCHED_OTHER, 50, attr);

  // Create message thread
  cr = pthread_create(&_messageThread, &attr, readMessageTsk, this);
  if(cr) {
    _errorCode = -130;
    snprintf((char *)_errorMessage,BRIDGE_MSG_SIZE - 1,
             "bridgeInit: message thread error");
    return(false);
  }
 
  _initialized = true;

  return(ret);
}

/*
 * Close unix socket
 *
 * @param: none
 *
 * @return: none
*/
void Bridge::close()
{

  ::close(_sock);
}

/*
 * Print message
 *
 * @param title: title, could be function name (const char *)
 * @param msg:   message (const char *)
 * @param mslLen: message length (int)
 *
 * @return: none
*/
void Bridge::printMessage(const char *title, const char *msg, int msgLen)
{

  // Use msgpack-c library to deserialized and print message
  msgpack_zone mempool;
  msgpack_object deserialized;
  msgpack_zone_init(&mempool, 2048);
  msgpack_unpack(msg, msgLen, NULL, &mempool, &deserialized);
  printf(" %s ", title);
  msgpack_object_print(stdout, deserialized);
  puts("");
  msgpack_zone_destroy(&mempool);
}

}

#endif
