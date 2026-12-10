// FCP SISSY - finestra dell'Audio Unit: l'host chiede la vista a questa classe (kAudioUnitProperty_CocoaUI).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>

#include "../ui/WebEditor.h"
#include "SissyAU.h"

@interface FCPSissyAUViewFactory : NSObject <AUCocoaUIBase>
@end

@implementation FCPSissyAUViewFactory
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"FCP SISSY"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size {
    void* core = nullptr;
    UInt32 sz = sizeof core;
    if (AudioUnitGetProperty(au, kSissyAUPropertyCore, kAudioUnitScope_Global, 0, &core, &sz) || !core) return nil;
    // il rack si scala da solo; sotto la misura predefinita le scritte diventano troppo piccole
    double w = size.width >= kSissyEditorWidth ? size.width : kSissyEditorWidth;
    double h = size.height >= kSissyEditorHeight ? size.height : kSissyEditorHeight;
    void* v = sissyCreateEditor((sissy::SissyCore*)core, sissyUiDir(), w, h);
    return (__bridge_transfer NSView*)v;
}
@end
