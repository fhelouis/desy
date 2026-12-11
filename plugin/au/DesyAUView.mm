// FCP DESY - finestra dell'Audio Unit: l'host chiede la vista a questa classe (kAudioUnitProperty_CocoaUI).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>

#include "../ui/WebEditor.h"
#include "DesyAU.h"

@interface FCPDesyAUViewFactory : NSObject <AUCocoaUIBase>
@end

@implementation FCPDesyAUViewFactory
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"FCP DESY"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size {
    void* core = nullptr;
    UInt32 sz = sizeof core;
    if (AudioUnitGetProperty(au, kDesyAUPropertyCore, kAudioUnitScope_Global, 0, &core, &sz) || !core) return nil;
    // il rack si scala da solo; sotto la misura predefinita le scritte diventano troppo piccole
    double w = size.width >= kDesyEditorWidth ? size.width : kDesyEditorWidth;
    double h = size.height >= kDesyEditorHeight ? size.height : kDesyEditorHeight;
    void* v = desyCreateEditor((desy::DesyCore*)core, desyUiDir(), w, h);
    return (__bridge_transfer NSView*)v;
}
@end
