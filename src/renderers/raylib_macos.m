#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include <stdbool.h>
#include <unistd.h>

static NSRunningApplication *raylib_macos_previous_application = nil;
static bool raylib_macos_cocoa_initialized = false;
static bool raylib_macos_window_open       = false;

static void raylib_macos_drain_events_once(double wait_seconds) {
    @autoreleasepool {
        if (NSApp == nil) return;

        NSDate *first_deadline = (wait_seconds > 0.0)
            ? [NSDate dateWithTimeIntervalSinceNow:wait_seconds]
            : [NSDate distantPast];

        NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:first_deadline
                                               inMode:NSDefaultRunLoopMode
                                              dequeue:YES];
        while (event != nil) {
            [NSApp sendEvent:event];
            event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                       untilDate:[NSDate distantPast]
                                          inMode:NSDefaultRunLoopMode
                                         dequeue:YES];
        }

        [NSApp updateWindows];
        [CATransaction flush];
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.0, false);
    }
}

void raylib_macos_prepare_before_init(void) {
    @autoreleasepool {
        NSRunningApplication *frontmost = [[NSWorkspace sharedWorkspace] frontmostApplication];

        if (frontmost != nil && frontmost.processIdentifier != getpid()) {
            [raylib_macos_previous_application release];
            raylib_macos_previous_application = [frontmost retain];
        }

        if (raylib_macos_cocoa_initialized && NSApp != nil) {
            [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
            [NSApp unhideWithoutActivation];
            raylib_macos_drain_events_once(0.0);
        }
    }
}

void raylib_macos_after_init(void) {
    raylib_macos_cocoa_initialized = true;
    raylib_macos_window_open       = true;

    @autoreleasepool {
        if (NSApp == nil) return;

        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp unhideWithoutActivation];

        if (@available(macOS 14.0, *)) {
            [NSApp activate];
        } else {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
            [NSApp activateIgnoringOtherApps:YES];
#pragma clang diagnostic pop
        }

        NSWindow *target_window = [NSApp mainWindow];

        if (target_window == nil) {
            NSArray<NSWindow *> *windows = [NSApp windows];

            if (windows.count > 0) {
                target_window = windows[0];
            }
        }

        if (target_window != nil) {
            [target_window makeKeyAndOrderFront:nil];
        }

        raylib_macos_drain_events_once(0.0);
    }
}

void raylib_macos_before_close_window(void) {
    raylib_macos_drain_events_once(0.0);
}

void raylib_macos_after_close_window(void) {
    raylib_macos_window_open = false;

    @autoreleasepool {
        if (NSApp == nil) return;

        NSArray<NSWindow *> *windows = [[NSApp windows] copy];

        for (NSWindow *window in windows) {
            if ([window isVisible]) {
                [window orderOut:nil];
            }
        }

        [windows release];

        raylib_macos_drain_events_once(0.0);

        if (raylib_macos_previous_application != nil && !raylib_macos_previous_application.terminated) {
            if (@available(macOS 14.0, *)) {
                [NSApp yieldActivationToApplication:raylib_macos_previous_application];
                [raylib_macos_previous_application activateWithOptions:0];
            } else {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
                [raylib_macos_previous_application activateWithOptions:NSApplicationActivateIgnoringOtherApps];
#pragma clang diagnostic pop
            }
        }

        [NSApp hide:nil];
        [NSApp deactivate];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];

        for (int i = 0; i < 10; i++) {
            raylib_macos_drain_events_once(0.005);

            if (![NSApp isActive]) {
                raylib_macos_drain_events_once(0.0);
                break;
            }
        }
    }
}

bool raylib_macos_cocoa_is_active_in_process(void) {
    return raylib_macos_cocoa_initialized;
}

bool raylib_macos_has_open_window(void) {
    return raylib_macos_window_open && NSApp != nil;
}

void raylib_macos_pump_events(void) {
    raylib_macos_drain_events_once(0.0);
}
