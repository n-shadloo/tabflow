#include "clicks.h"

#import <AppKit/AppKit.h>

static int pending_clicks = 0;

void start_click_watch()
{
    [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown handler:^NSEvent *(NSEvent *event) {
        // ignore clicks on the title bar
        NSView *view = event.window.contentView;
        if (view != nil)
        {
            NSPoint point = [view convertPoint:event.locationInWindow fromView:nil];
            if (NSPointInRect(point, view.bounds))
            {
                pending_clicks++;
            }
        }
        return event;
    }];
}

bool take_click()
{
    bool clicked = pending_clicks > 0;
    pending_clicks = 0;
    return clicked;
}
