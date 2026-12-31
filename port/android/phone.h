// 编安卓版画面时排在最前：手机上视图、窗口这几类叫 UIKit 的名字。kit.mm 里写的 NSView 在这里就是 UIView，和 main/app/view.h 手机那半边对得上
#pragma once
#include "TargetConditionals.h"
#define NSView UIView
#define NSWindow UIWindow
#define NSColor UIColor
#define NSFont UIFont
#define NSScreen UIScreen
#define NSResponder UIResponder
#define NSEdgeInsets UIEdgeInsets
#define NSEvent StageEvent
#define viewDidMoveToWindow didMoveToWindow
