// Included by each edition test harness after its Ui object is constructed.
// The test host supplies already-decoded mock orientation and input values.
extern "C" {
unsigned attachStick(int side, int turn) {
    return ui.connectStick({stick::Side(side),stick::Turn(turn)});
}
int stickOnlyMode(bool enabled) { return ui.joystick.enableStickOnly(enabled); }
void detachStick() { ui.detachStick(); }
int previewStick(int side,int turn) {
    return ui.joystick.preview({stick::Side(side),stick::Turn(turn)});
}
int confirmStick(bool save) { return ui.joystick.confirm(save); }
unsigned stickProfile() { return ui.joystick.profile(); }
int restoreStick(unsigned p) { return ui.joystick.restore(p); }
const char *stickStatus() { return ui.joystick.status(); }
int setStick(int side, int turn, int dead, int trigger, unsigned flags) {
    return ui.joystick.configure({stick::Side(side),stick::Turn(turn)},dead,trigger,flags);
}
int onStick(unsigned ticket,int x,int y,unsigned buttons) {
    return int(ui.navigate(ticket,x,y,buttons));
}
}
