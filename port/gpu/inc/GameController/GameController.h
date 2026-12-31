// 手柄：苹果的 GameController 那几个类，底下是系统的 XInput（Xbox 一类）。实现在 odds.mm
#pragma once
#include "../ui.h"
#ifdef __OBJC__
@class GCController,GCExtendedGamepad;
@interface GCControllerElement:NSObject @end
@interface GCControllerButtonInput:GCControllerElement{@public float v;} @property(readonly) float value;@property(readonly) BOOL isPressed;@property(readonly,getter=isPressed) BOOL pressed;@end
@interface GCControllerAxisInput:GCControllerElement{@public float v;} @property(readonly) float value;@end
@interface GCControllerDirectionPad:GCControllerElement @property(readonly) GCControllerAxisInput *xAxis,*yAxis;@property(readonly) GCControllerButtonInput *up,*down,*left,*right;@end
@interface GCExtendedGamepad:NSObject @property(readonly,weak) GCController *controller;@property(readonly) GCControllerButtonInput *buttonA,*buttonB,*buttonX,*buttonY,*leftShoulder,*rightShoulder,*leftTrigger,*rightTrigger,*buttonMenu,*buttonOptions,*leftThumbstickButton,*rightThumbstickButton;@property(readonly) GCControllerDirectionPad *dpad,*leftThumbstick,*rightThumbstick;@property(copy) void(^valueChangedHandler)(GCExtendedGamepad *g,GCControllerElement *e);@end
typedef NSInteger GCControllerPlayerIndex;enum{GCControllerPlayerIndexUnset=-1};
@interface GCController:NSObject @property(class,readonly) NSArray<GCController*> *controllers;@property(readonly) GCExtendedGamepad *extendedGamepad;@property(readonly) NSString *productCategory,*vendorName;@property GCControllerPlayerIndex playerIndex;@end
#define GCControllerDidConnectNotification @"GCControllerDidConnect"
#define GCControllerDidDisconnectNotification @"GCControllerDidDisconnect"
#endif
