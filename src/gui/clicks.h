#pragma once

// on macOS a trackpad tap presses and releases within one frame, so raylib misses it
// this catches the press as soon as it happens
void start_click_watch();

// true if there was a click since the last call
bool take_click();
