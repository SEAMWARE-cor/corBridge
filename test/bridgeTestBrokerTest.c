//
// FILE            bridgeTestBrokerTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// The broker of the bridges' unit tests, itself: every slot filled, what is said written down, a request handed to a handler
//
#include <stdlib.h>                                   // malloc
#include <string.h>                                   // memset, strlen, strdup

#include "corBase/corUnitTest.h"                      // COR_TEST, COR_CHECK*

#include "../bridgeTestBroker.c"                      // compiled here: it is in no archive



COR_TEST(everyCallIsWrittenDown)
{
  const BridgeBroker* bP = &testBroker;

  COR_CHECK_STR(testBrokerSaid(), "");
  COR_CHECK_INT(bP->abiVersion, BRIDGE_ABI_VERSION);
  COR_CHECK_INT(bP->sampleIn("b", "e", "1", 2), BRIDGE_OK);
  bP->logFunction(BRIDGE_LOG_WARNING, "f.c", 1, "f", "a message");
  bP->sampleQualifiedIn("b", "e", "d", NULL, "1", 2);
  bP->replyIn("b", "e", 7, "d", "s", "1", 2);
  bP->goalEventIn("b", "e", 7, "g", "a", BridgeGoalAccepted, false, "s", "1", 2);
  bP->goalEventPartIn("b", "e", 7, "g", "a", BridgeGoalSucceeded, true, BridgeGoalPartResult, "s", "1", 2);
  bP->sampleMetaIn("b", "e", "1", "{}", 2);
  bP->replyMetaIn("b", "e", 7, "d", "s", "1", "{}", 2);
  bP->goalEventMetaIn("b", "e", 7, "g", "a", BridgeGoalSucceeded, true, BridgeGoalPartResult, "s", "1", "{}", 2);
  bP->replyExchangeIn("b", "e", 7, "d", "rs", "0", "rm", 1, "s", "1", "{}", 2);
  bP->endpointDiscoveredIn("b", "e", 1);
  bP->serviceUpdateIn("b", "x", "completed", NULL, "1", NULL);
  bP->channelStatusIn("b", "e", BridgeChannelDormant, "why");
  COR_CHECK_STR(testBrokerSaid(), "sampleIn b e 1 2\n"
                                  "log 1 a message\n"
                                  "sampleQualifiedIn b e d - 1 2\n"
                                  "replyIn b e 7 d s 1 2\n"
                                  "goalEventIn b e 7 g a 1 0 s 1 2\n"
                                  "goalEventPartIn b e 7 g a 4 1 3 s 1 2\n"
                                  "sampleMetaIn b e 1 {} 2\n"
                                  "replyMetaIn b e 7 d s 1 {} 2\n"
                                  "goalEventMetaIn b e 7 g a 4 1 3 s 1 {} 2\n"
                                  "replyExchangeIn b e 7 d rs 0 rm 1 s 1 {} 2\n"
                                  "endpointDiscoveredIn b e 1\n"
                                  "serviceUpdateIn b x completed - 1 -\n"
                                  "channelStatusIn b e 1 why\n");
  testBrokerForget();
  COR_CHECK_STR(testBrokerSaid(), "");

  testBrokerAnswer = BRIDGE_BAD_INPUT;
  COR_CHECK_INT(bP->sampleIn("b", "e", "1", 2), BRIDGE_BAD_INPUT);
  COR_CHECK(testBrokerAwait("e 1", 10) == true);
  COR_CHECK(testBrokerAwait("e 2", 10) == false);
}



COR_TEST(noRoomLeft)
{
  char* big = malloc(100 * 1024);

  memset(big, 'x', 100 * 1024 - 1);
  big[100 * 1024 - 1] = 0;
  testBroker.sampleIn("b", "e", big, 1);
  testBroker.sampleIn("b", "e", big, 2);
  int len = strlen(testBrokerSaid());
  testBroker.sampleIn("b", "e", big, 3);              // no room for it: not written, and nothing of it
  COR_CHECK_INT(strlen(testBrokerSaid()), len);
  testBroker.sampleIn("b", "e", "4", 4);
  COR_CHECK_INT(strlen(testBrokerSaid()), len + (int) strlen("sampleIn b e 4 4\n"));
  free(big);
}



static int handler(const BridgeHttpRequest* reqP, char** bodyP, const char** contentTypeP)
{
  const char* d = reqP->param(reqP, "d");
  const char* k = reqP->param(reqP, "k");

  COR_CHECK_STR(reqP->bridgeName, "b");
  COR_CHECK_INT(reqP->port, 8080);
  COR_CHECK_INT(reqP->bodyLen, strlen(reqP->body));

  if ((d == NULL) || (reqP->bodyTooBig == 1))
    return (reqP->bodyTooBig == 1) ? 413 : 400;

  COR_CHECK_STR(d, "lamp1");
  COR_CHECK_STR(k, "key");
  COR_CHECK_STR(reqP->param(reqP, "x"), NULL);
  COR_CHECK_STR(reqP->header(reqP, "content-type"), "text/plain");
  COR_CHECK_STR(reqP->header(reqP, "Last"), "1");
  *bodyP        = strdup(reqP->body);
  *contentTypeP = "text/plain";
  return 200;
}

COR_TEST(aRequestToTheHandler)
{
  COR_CHECK_INT(testBrokerHttp("GET", "/", NULL, NULL, NULL), -1);

  testBrokerAnswer = BRIDGE_ERR;                      // the port is taken: no handler
  COR_CHECK_INT(testBroker.httpListen("b", 8080, handler), BRIDGE_ERR);
  COR_CHECK_INT(testBrokerHttp("GET", "/", NULL, NULL, NULL), -1);

  testBrokerAnswer = BRIDGE_OK;
  COR_CHECK_INT(testBroker.httpListen("b", 8080, handler), BRIDGE_OK);
  COR_CHECK_STR(testBrokerSaid(), "httpListen b 8080\nhttpListen b 8080\n");
  COR_CHECK_INT(testBrokerHttp("POST", "/iot", "k=key&d=lamp1", "Content-Type: text/plain\nLast: 1", "on"), 200);
  COR_CHECK_STR(testBrokerHttpBody, "on");
  COR_CHECK_STR(testBrokerHttpType, "text/plain");
  COR_CHECK_INT(testBrokerHttp("POST", "/iot", NULL, NULL, NULL), 400);
  COR_CHECK_STR(testBrokerHttpBody, NULL);
  testBrokerHttpTooBig = 1;
  COR_CHECK_INT(testBrokerHttp("POST", "/iot", NULL, NULL, NULL), 413);
}
