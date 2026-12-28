#ifndef CORBRIDGE_BRIDGETESTBROKER_H_
#define CORBRIDGE_BRIDGETESTBROKER_H_

//
// FILE            bridgeTestBroker.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// bridgeTestBroker - the broker's side of the contract, for a bridge's unit tests
//
// A bridge's test program compiles bridgeTestBroker.c and gives testBroker to the plugin's init, as the broker gives its own.
// Every call the plugin makes is written down, a line each: the function's name and its arguments, a NULL as "-":
//
//   BridgeDriver driver = { .abiVersion = BRIDGE_ABI_VERSION };
//   bridgeRegister(&driver);
//   driver.init("bridges.json", &testBroker);
//   ...
//   COR_CHECK_STR(testBrokerSaid(), "sampleIn tmpl tank1/level 42.5 1000\n");
//
#include <stdbool.h>                                  // bool

#include "corBridge/BridgeBroker.h"                   // BridgeBroker, BridgeHttpHandler



// -----------------------------------------------------------------------------
//
// testBroker - what a plugin's init is given. A test may change it: an older abiVersion, a function that is NULL
//
extern BridgeBroker testBroker;



// -----------------------------------------------------------------------------
//
// testBrokerAnswer - what every call answers; BRIDGE_OK until a test says otherwise
//
extern int testBrokerAnswer;



// -----------------------------------------------------------------------------
//
// testBrokerSaid / testBrokerForget - the calls so far, a line each ("" for none), and none of them any more
//
extern const char* testBrokerSaid(void);
extern void        testBrokerForget(void);



// -----------------------------------------------------------------------------
//
// testBrokerAwait - wait until one of the calls has this text in it; false: not within the time
//
// For a plugin that calls from a thread of its own.
//
extern bool testBrokerAwait(const char* text, int timeoutMs);



// -----------------------------------------------------------------------------
//
// testBrokerHttp - a request to the handler the plugin gave httpListen (the last one, any port): the status it answers
//
// params "k=v&d=x", as they are, with no decoding; headers "Name: value\nName: value"; either may be NULL. The answer's
// body is in testBrokerHttpBody (NULL: none), its content type in testBrokerHttpType - until the next request.
// -1: no handler. testBrokerHttpTooBig: the requests' bodyTooBig, 0 until a test says otherwise.
//
extern int         testBrokerHttp(const char* method, const char* path, const char* params, const char* headers, const char* body);
extern char*       testBrokerHttpBody;
extern const char* testBrokerHttpType;
extern int         testBrokerHttpTooBig;

#endif  // CORBRIDGE_BRIDGETESTBROKER_H_
