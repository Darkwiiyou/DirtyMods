// Read through the normal settings parser without touching the player's profile.
#include "../src/settings.h"
#include "../src/paths.h"
#include <cassert>

namespace paths {
std::wstring Data(const wchar_t* file) { return file; }
FILE* Read(const std::wstring&) {
    FILE* f=nullptr;
    assert(tmpfile_s(&f)==0 && f);
    fputs("nan = nan\ninf = -inf\nlarge = 1e100\noverflow = 1e999\n"
          "empty = \ntrailing = 5oops\nvalid = 1.25e-2  \nzero = 0\nnegative = -1\n",f);
    rewind(f);
    return f;
}
FILE* Write(const std::wstring&) { return nullptr; }
bool Commit(FILE*,const std::wstring&) { return false; }
}

int main() {
    for (auto key:{"missing","nan","inf","overflow","empty","trailing"}) {
        assert(settings::F(key,3)==3 && settings::D(key,4)==4);
    }
    assert(settings::F("large",3)==3 && settings::D("large",4)==1e100);
    assert(settings::F("valid",3)==0.0125f && settings::D("valid",4)==0.0125);
    assert(settings::F("negative",3)==-1 && settings::F("negative",3,0,5)==3);
    assert(settings::F("zero",3)==0);
    assert(settings::I("zero",3)==0 && settings::I("negative",3)==-1);
    assert(settings::I("large",3)==3 && settings::I("valid",3)==3);
    std::puts("Settings: malformed, nonfinite, overflow, valid zero and scientific values passed.");
}
