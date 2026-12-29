//
// FILE            corBridgeTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBridge/BridgeBroker.h"     // BRIDGE_ABI_VERSION
#include "corBridge/BridgeDriver.h"     // BridgeChannelKind, BridgeDirection
#include "corBridge/BridgeServer.h"     // compiles beside the other two
#include "corBridge/corBridge.h"
#include "corBridge/version.h"          // CORBRIDGE_VERSION


COR_TEST(versions)
{
  COR_CHECK_STR(corBridgeVersion(), CORBRIDGE_VERSION);
  COR_CHECK_INT(corBridgeAbiVersion(), BRIDGE_ABI_VERSION);
}


COR_TEST(kinds)
{
  COR_CHECK_STR(corBridgeKindName(BridgeChannelTopic),   "topic");
  COR_CHECK_STR(corBridgeKindName(BridgeChannelService), "service");
  COR_CHECK_STR(corBridgeKindName(BridgeChannelAction),  "action");
  COR_CHECK_STR(corBridgeKindName(-1),   "invalid");
  COR_CHECK_STR(corBridgeKindName(1000), "invalid");

  COR_CHECK_INT(corBridgeKindFromName("topic"),   BridgeChannelTopic);
  COR_CHECK_INT(corBridgeKindFromName("service"), BridgeChannelService);
  COR_CHECK_INT(corBridgeKindFromName("action"),  BridgeChannelAction);
}


COR_TEST(directions)
{
  COR_CHECK_STR(corBridgeDirectionName(BridgeDirectionIn),   "in");
  COR_CHECK_STR(corBridgeDirectionName(BridgeDirectionOut),  "out");
  COR_CHECK_STR(corBridgeDirectionName(BridgeDirectionBoth), "both");
  COR_CHECK_STR(corBridgeDirectionName(-1),   "invalid");
  COR_CHECK_STR(corBridgeDirectionName(1000), "invalid");

  COR_CHECK_INT(corBridgeDirectionFromName("in"),   BridgeDirectionIn);
  COR_CHECK_INT(corBridgeDirectionFromName("out"),  BridgeDirectionOut);
  COR_CHECK_INT(corBridgeDirectionFromName("both"), BridgeDirectionBoth);
}


COR_TEST(namesOfNothing)
{
  const char* nameV[] = { NULL, "", "Topic", "topics", "topi", "invalid", "IN", "in ", "bot" };

  for (unsigned int ix = 0; ix < sizeof(nameV) / sizeof(nameV[0]); ix++)
  {
    COR_CHECK_INT(corBridgeKindFromName(nameV[ix]), -1);
    COR_CHECK_INT(corBridgeDirectionFromName(nameV[ix]), -1);
  }
}
