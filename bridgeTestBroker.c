//
// FILE            bridgeTestBroker.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <pthread.h>                                  // pthread_mutex_*
#include <stdarg.h>                                   // va_list
#include <stdbool.h>                                  // bool
#include <stdio.h>                                    // snprintf, vsnprintf
#include <stdlib.h>                                   // free
#include <string.h>                                   // strlen, strstr, strchr, memcpy
#include <strings.h>                                  // strncasecmp
#include <time.h>                                     // nanosleep

#include "corBridge/bridgeTestBroker.h"               // Own interface



// -----------------------------------------------------------------------------
//
// The calls, written down - under the mutex: a plugin calls from its own threads too
//
static pthread_mutex_t  mutex = PTHREAD_MUTEX_INITIALIZER;
static char             said[256 * 1024];
static int              saidLen = 0;

int                testBrokerAnswer   = BRIDGE_OK;
char*              testBrokerHttpBody = NULL;
const char*        testBrokerHttpType = NULL;
int                testBrokerHttpTooBig = 0;
static char        httpBridge[64];
static int         httpPort     = 0;
static BridgeHttpHandler httpHandler = NULL;



// -----------------------------------------------------------------------------
//
// say - one call written down: the function's name, and its arguments by the format - 's' a string, 'l' a long long
//
static int say(const char* function, const char* format, ...)
{
  va_list args;

  pthread_mutex_lock(&mutex);

  int left = sizeof(said) - saidLen;
  int len  = snprintf(&said[saidLen], left, "%s", function);

  va_start(args, format);
  for (const char* fP = format; (*fP != 0) && (len < left); fP++)
  {
    if (*fP == 's')
    {
      const char* s = va_arg(args, const char*);
      len += snprintf(&said[saidLen + len], left - len, " %s", (s != NULL) ? s : "-");
    }
    else
      len += snprintf(&said[saidLen + len], left - len, " %lld", va_arg(args, long long));
  }
  va_end(args);

  if (len + 1 < left)
  {
    said[saidLen + len]     = '\n';
    said[saidLen + len + 1] = 0;
    saidLen += len + 1;
  }
  else
    said[saidLen] = 0;                                // full: this call is not in it

  pthread_mutex_unlock(&mutex);
  return testBrokerAnswer;
}



// -----------------------------------------------------------------------------
//
// The broker's functions
//
static int sampleIn(const char* bridgeName, const char* endpoint, const char* json, int64_t publishTime)
{
  return say("sampleIn", "sssl", bridgeName, endpoint, json, (long long) publishTime);
}

static void logFunction(int severity, const char* fileName, int lineNo, const char* funcName, const char* msg)
{
  (void) fileName;
  (void) lineNo;
  (void) funcName;
  say("log", "ls", (long long) severity, msg);
}

static int sampleQualifiedIn(const char* bridgeName, const char* endpoint, const char* datasetId, const char* subAttrName, const char* json, int64_t publishTime)
{
  return say("sampleQualifiedIn", "sssssl", bridgeName, endpoint, datasetId, subAttrName, json, (long long) publishTime);
}

static int replyIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* datasetId, const char* subAttrName, const char* json, int64_t publishTime)
{
  return say("replyIn", "sslsssl", bridgeName, endpoint, (long long) token, datasetId, subAttrName, json, (long long) publishTime);
}

static int goalEventIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* goalId, const char* goalAlias, int state, bool final, const char* subAttrName, const char* json, int64_t publishTime)
{
  return say("goalEventIn", "sslssllssl", bridgeName, endpoint, (long long) token, goalId, goalAlias, (long long) state, (long long) final, subAttrName, json, (long long) publishTime);
}

static int goalEventPartIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* goalId, const char* goalAlias, int state, bool final, int part, const char* subAttrName, const char* json, int64_t publishTime)
{
  return say("goalEventPartIn", "sslsslllssl", bridgeName, endpoint, (long long) token, goalId, goalAlias, (long long) state, (long long) final, (long long) part, subAttrName, json, (long long) publishTime);
}

static int sampleMetaIn(const char* bridgeName, const char* endpoint, const char* json, const char* meta, int64_t publishTime)
{
  return say("sampleMetaIn", "ssssl", bridgeName, endpoint, json, meta, (long long) publishTime);
}

static int replyMetaIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* datasetId, const char* subAttrName, const char* json, const char* meta, int64_t publishTime)
{
  return say("replyMetaIn", "sslssssl", bridgeName, endpoint, (long long) token, datasetId, subAttrName, json, meta, (long long) publishTime);
}

static int goalEventMetaIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* goalId, const char* goalAlias, int state, bool final, int part, const char* subAttrName, const char* json, const char* meta, int64_t publishTime)
{
  return say("goalEventMetaIn", "sslsslllsssl", bridgeName, endpoint, (long long) token, goalId, goalAlias, (long long) state, (long long) final, (long long) part, subAttrName, json, meta, (long long) publishTime);
}

static int replyExchangeIn(const char* bridgeName, const char* endpoint, uint64_t token, const char* datasetId, const char* requestSubAttrName, const char* requestJson, const char* requestMeta, int64_t requestTime, const char* subAttrName, const char* json, const char* meta, int64_t publishTime)
{
  return say("replyExchangeIn", "sslsssslsssl", bridgeName, endpoint, (long long) token, datasetId, requestSubAttrName, requestJson, requestMeta, (long long) requestTime, subAttrName, json, meta, (long long) publishTime);
}

static int endpointDiscoveredIn(const char* bridgeName, const char* endpoint, int kind)
{
  return say("endpointDiscoveredIn", "ssl", bridgeName, endpoint, (long long) kind);
}

static int serviceUpdateIn(const char* bridgeName, const char* executionId, const char* status, const char* progressJson, const char* outputJson, const char* errorJson)
{
  return say("serviceUpdateIn", "ssssss", bridgeName, executionId, status, progressJson, outputJson, errorJson);
}

static int channelStatusIn(const char* bridgeName, const char* endpoint, int status, const char* reason)
{
  return say("channelStatusIn", "ssls", bridgeName, endpoint, (long long) status, reason);
}

static int httpListen(const char* bridgeName, unsigned short port, BridgeHttpHandler handler)
{
  if (testBrokerAnswer == BRIDGE_OK)
  {
    snprintf(httpBridge, sizeof(httpBridge), "%s", bridgeName);
    httpPort    = port;
    httpHandler = handler;
  }

  return say("httpListen", "sl", bridgeName, (long long) port);
}



// -----------------------------------------------------------------------------
//
// testBroker -
//
BridgeBroker testBroker =
{
  .abiVersion           = BRIDGE_ABI_VERSION,
  .sampleIn             = sampleIn,
  .logFunction          = logFunction,
  .sampleQualifiedIn    = sampleQualifiedIn,
  .replyIn              = replyIn,
  .goalEventIn          = goalEventIn,
  .goalEventPartIn      = goalEventPartIn,
  .sampleMetaIn         = sampleMetaIn,
  .replyMetaIn          = replyMetaIn,
  .goalEventMetaIn      = goalEventMetaIn,
  .replyExchangeIn      = replyExchangeIn,
  .endpointDiscoveredIn = endpointDiscoveredIn,
  .serviceUpdateIn      = serviceUpdateIn,
  .channelStatusIn      = channelStatusIn,
  .httpListen           = httpListen
};



// -----------------------------------------------------------------------------
//
// testBrokerSaid - a copy: the plugin's threads may go on calling
//
const char* testBrokerSaid(void)
{
  static char copy[sizeof(said)];

  pthread_mutex_lock(&mutex);
  memcpy(copy, said, saidLen + 1);
  pthread_mutex_unlock(&mutex);

  return copy;
}



// -----------------------------------------------------------------------------
//
// testBrokerForget -
//
void testBrokerForget(void)
{
  pthread_mutex_lock(&mutex);
  saidLen = 0;
  said[0] = 0;
  pthread_mutex_unlock(&mutex);
}



// -----------------------------------------------------------------------------
//
// testBrokerAwait - looks every millisecond
//
bool testBrokerAwait(const char* text, int timeoutMs)
{
  struct timespec ms = { 0, 1000000 };

  for (int ix = 0; ix <= timeoutMs; ix++)
  {
    if (strstr(testBrokerSaid(), text) != NULL)
      return true;

    nanosleep(&ms, NULL);
  }

  return false;
}



// -----------------------------------------------------------------------------
//
// The request's params and headers - valueOf: "<key><sep><value><end>..." -> the key's value, in a buffer of its own
//
typedef struct TestRequest
{
  const char*  params;
  const char*  headers;
  char         value[4][1024];                        // as many as a handler looks at one time
  int          valueIx;
} TestRequest;

static const char* valueOf(TestRequest* rP, const char* list, const char* key, const char* sep, char end)
{
  int keyLen = strlen(key);

  for (const char* p = list; p != NULL; p = strchr(p, end), p = (p != NULL) ? p + 1 : NULL)
  {
    if ((strncasecmp(p, key, keyLen) != 0) || (strncmp(&p[keyLen], sep, strlen(sep)) != 0))
      continue;

    const char* start = &p[keyLen + strlen(sep)];
    const char* stop  = strchr(start, end);
    char*       value = rP->value[rP->valueIx++ % 4];

    snprintf(value, sizeof(rP->value[0]), "%.*s", (int) ((stop != NULL) ? stop - start : (long) strlen(start)), start);
    return value;
  }

  return NULL;
}

static const char* param(const BridgeHttpRequest* reqP, const char* key)
{
  TestRequest* rP = (TestRequest*) reqP->opaque;
  return valueOf(rP, rP->params, key, "=", '&');
}

static const char* header(const BridgeHttpRequest* reqP, const char* key)
{
  TestRequest* rP = (TestRequest*) reqP->opaque;
  return valueOf(rP, rP->headers, key, ": ", '\n');
}



// -----------------------------------------------------------------------------
//
// testBrokerHttp -
//
int testBrokerHttp(const char* method, const char* path, const char* params, const char* headers, const char* body)
{
  if (httpHandler == NULL)
    return -1;

  TestRequest       tr  = { .params = params, .headers = headers };
  BridgeHttpRequest req =
  {
    .method     = method,
    .path       = path,
    .body       = (body != NULL) ? body : "",
    .bodyLen    = (body != NULL) ? (int) strlen(body) : 0,
    .bodyTooBig = testBrokerHttpTooBig,
    .param      = param,
    .header     = header,
    .opaque     = &tr,
    .bridgeName = httpBridge,
    .port       = httpPort
  };

  if (testBrokerHttpBody != NULL) free(testBrokerHttpBody);
  testBrokerHttpBody = NULL;
  testBrokerHttpType = NULL;

  return httpHandler(&req, &testBrokerHttpBody, &testBrokerHttpType);
}
