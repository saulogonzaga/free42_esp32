#include <initializer_list>
#include "calculator.h"
#include "lcd_text.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include "free42/core_main.h"
#include "free42/core_helpers.h"
static uint32_t clockMs = 0;
namespace device {
uint32_t now() { return clockMs; }
void delayMs(int ms) { clockMs += ms; }
uint32_t available() { return 128000; }
uint32_t random32() { return rand(); }
void print(const char *s,int len) { fwrite(s,1,len,stdout); }
void beep(int) {}
}
static void show() { Frame f; f.render(); f.printSerial(); }
static void keys(std::initializer_list<int> ids) { for (int id : ids) calc::tap(id); }
#include "keypad.h"

static void expect(int row, const char *prefix) {
    Frame frame;
    frame.render();
    size_t length = strlen(prefix);
    if (length > 20 || memcmp(frame.cells[row], prefix, length)) {
        show();
        fprintf(stderr, "linha %d, esperado [%s]\n", row+1, prefix);
        abort();
    }
}

static void testKeypad() {
    int count[38] = {};
    for (const auto &line : board::keys)
        for (int key : line) ++count[key];
    for (int i = 1; i <= 37; ++i) assert(count[i] == 1);
    assert(board::keys[6][0] == calc::exitKey);
    Keypad pad;
    assert(pad.update(1, 0) == 0);
    assert(pad.update(0, 4) == 0);
    assert(pad.update(1, 6) == 0);
    assert(pad.update(1, 25) == 1);
    assert(pad.update(-1, 30) == 1);
    assert(pad.update(-1, 50) == 0);
    assert(pad.update(2, 51) == 0);
    assert(pad.update(2, 80) == 0);
    pad.update(0, 81); pad.update(0, 100);
    pad.update(33, UINT32_MAX-10);
    assert(pad.update(33, 9) == 33);
}

static void testBattery() {
    const char *path = "build/low.bin";
    calc::start(path, false);
    calc::sampleBattery(false);
    assert(virtual_flag_handler(FLAGOP_FS_T,49) == ERR_NO);
    keys({30,13,31,37});
    calc::sampleBattery(true);
    clockMs += 499;
    calc::sampleBattery(true);
    calc::sampleBattery(false);
    assert(!(calc::screen.status & calc::LowBattery));
    clockMs = UINT32_MAX - 200;
    calc::sampleBattery(true);
    calc::press(3);
    clockMs += 500;
    calc::sampleBattery(true);
    calc::tick();
    assert(calc::screen.status & calc::Pending); // wait for release
    assert(virtual_flag_handler(FLAGOP_FS_T,49) == ERR_YES);
    calc::release();
    calc::tick();
    assert(!(calc::screen.status & (calc::Pending|calc::StorageError)));
    keys({29,13});
    clockMs += 1500;
    calc::sampleBattery(true);
    calc::tick();
    assert(calc::screen.status & calc::Pending); // no repeated early writes
    calc::sampleBattery(false);
    clockMs += 2999;
    calc::sampleBattery(false);
    assert(calc::screen.status & calc::LowBattery);
    ++clockMs;
    calc::sampleBattery(false);
    assert(virtual_flag_handler(FLAGOP_FC_T,49) == ERR_YES);
    calc::sampleBattery(true);
    clockMs += 500;
    calc::sampleBattery(true);
    calc::tick();
    assert(!(calc::screen.status & calc::Pending));
    core_cleanup();
    calc::start(path,true);
    assert(!(calc::screen.status & (calc::LowBattery|calc::StorageError)));
    expect(2,"x:1,0000");
    core_cleanup();
    puts("OK: LBO, flag 49, transientes, recuperacao e salvamento em bateria baixa");
}

void testPanel();
int main() {
    setbuf(stdout,nullptr); testKeypad();
    const char *path = "build/test.bin";
    calc::start(path,false);
    expect(1,"Memory Clear        ");
    keys({30,13,31,37}); // 2 ENTER 3 +
    expect(2, "x:5,0000");
    keys({28,14}); // LASTX
    expect(1, "Y:5,0000");
    expect(2, "x:3,0000");
    keys({32}); // 5 - 3
    expect(2, "x:2,0000");
    keys({28,3}); // square
    expect(2, "x:4,0000");
    keys({3}); // square root
    expect(2, "x:2,0000");
    keys({34,35,29,13,34,35,30,37}); // 0.1 + 0.2
    expect(2, "x:0,3000");
    keys({31,34,10}); // 30 SIN
    expect(2, "x:0,5000");
    keys({28,15});
    expect(2,"1:DEG* 2:RAD  3:GRAD");
    keys({2,33});
    expect(0,"RAD");
    keys({28,9,30,22,10}); // sin(pi/2)
    expect(2,"x:1,0000");
    keys({28,37});
    expect(2,"1:FCN  2:PGM  3:REAL");
    expect(3,"4:CPX  5:MAT  6:MEM");
    keys({33,25,7,34,29}); // STO 01
    keys({21,13,8,34,29}); // 9 ENTER RCL 01
    expect(2,"x:5,0000");
    keys({28,36,28,3,28,36}); // program: x^2
    keys({28,6,35,34,34,34,34}); // GTO .0000
    keys({20,36}); // 8 R/S
    expect(2,"x:64,0000");
    clockMs = UINT32_MAX - 100;
    keys({28,35}); // SHOW timeout crossing millis rollover
    assert(!calc::idle());
    clockMs += 2001;
    calc::tick();
    assert(calc::idle());
    calc::press(3);
    clockMs += 251; calc::tick();
    clockMs += 1751; calc::tick();
    expect(1,"NULL");
    calc::release();
    expect(2,"x:64,0000");
    clockMs += calc::saveDelay + 1;
    calc::tick();
    assert(!(calc::screen.status & (calc::Pending | calc::StorageError)));
    keys({29,30,13,28,33}); // 12 ENTER OFF
    assert(calc::screen.status & calc::Off);
    assert(!(calc::screen.status & (calc::Pending | calc::StorageError)));
    calc::tap(33);
    expect(2,"x:12,0000");
    core_cleanup();
    calc::start(path,true);
    assert(!(calc::screen.status & calc::StorageError));
    expect(2,"x:12,0000");
    expect(0,"RAD");
    keys({8,34,29,36}); // RCL 01, R/S
    expect(2,"x:25,0000");
    keys({28,15});
    assert(calc::save());
    core_cleanup();
    calc::start(path,true);
    expect(2,"1:DEG  2:RAD* 3:GRAD");
    keys({33,29,13,34,22});
    expect(1,"Divide by 0");
    core_cleanup();

    FILE *bad = fopen("build/bad.bin","wb");
    assert(bad); fputs("bad!",bad); fclose(bad);
    calc::start("build/bad.bin",true);
    keys({30,13});
    assert(!calc::save() && (calc::screen.status & calc::StorageError));
    core_cleanup();
    calc::start("build/no-dir/file",false);
    keys({29});
    assert(!calc::save() && (calc::screen.status & calc::StorageError));
    core_cleanup();
    calc::start(nullptr,false);
    keys({28,33});
    assert(!(calc::screen.status & calc::Off)); // failed save must be visible
    keys({31,13,24,28,7});
    expect(2,"x:3,0000 i4,0000");
    keys({28,21});
    expect(2,"1:NEW  2:INV  3:DET");
    keys({33});
    assert(calc::screen.status & calc::StorageError);
    memcpy(lcdText.lines[0],"12345678901234567890AB",22);
    memcpy(lcdText.lines[1],"12345678901234567890CD",22);
    expect(0,"12345678901234567890");
    expect(1,"AB");
    expect(2,"12345678901234567890");
    expect(3,"CD");
    core_cleanup();
    testBattery();
    testPanel();
    core_cleanup();
    puts("OK: teclado, LCD, RPN, decimal, trigonometria, menus, programa, memoria e temporizadores");
}
