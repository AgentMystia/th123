#include "input/menu_connect.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_assets.h"
#include "core/sound.h"

void CMenuConnect::BeginPort() {
    ShowMessage("使用するポート番号を入力してください");
    const CInputManager* controller = MenuInput();
    editor.horizontal.Bind(controller, MenuCursor::kHorizontal, 5);
    editor.vertical.Bind(controller, MenuCursor::kVertical, 10);
    editor.vertical.index = 9 - (port / 10000) % 10;
}

void CMenuConnect::BeginAddress() {
    ShowMessage("接続先のアドレスを入力してください");
    const CInputManager* controller = MenuInput();
    editor.horizontal.Bind(controller, MenuCursor::kHorizontal, 17);
    editor.vertical.Bind(controller, MenuCursor::kVertical, 10);
    editor.vertical.index = 9 - (address[0] / 100) % 10;
}

static __forceinline int DecimalPlace(int position) {
    int place = 1;
    for (int i = 0; i < position; ++i) {
        place *= 10;
    }
    return place;
}

// Up increments a digit. Rebuild the fixed-width field without carrying to its neighbors.
template<int digits, class T>
static __forceinline void SetDigit(T& field, int position, MenuGrid& editor) {
    unsigned previous = field;
    field = 0;
    int place = 1;
    for (int i = 0; i < digits; ++i) {
        if (position == i) {
            field += (9 - editor.vertical.index) * place;
        } else {
            field += (previous % 10) * place;
        }
        previous /= 10;
        place *= 10;
    }
}

DialogResult CMenuConnect::EditPort() {
    unsigned char movement = editor.Update();
    if (movement & 1) {
        PlaySystemSound(kMenuMove);
        editor.vertical.index = 9 - (port / DecimalPlace(4 - editor.horizontal.index)) % 10;
    } else if (movement & 2) {
        PlaySystemSound(kMenuMove);
        SetDigit<5>(port, 4 - editor.horizontal.index, editor);
    } else if (MenuCounters()->buttons[0] == 1) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuConfirm);
        return kDialogAccepted;
    } else if (MenuCounters()->buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuCancel);
        return kDialogCanceled;
    }
    return kDialogWaiting;
}

DialogResult CMenuConnect::EditAddress() {
    unsigned char movement = editor.Update();
    bool octet = editor.horizontal.index < 12;
    int group;
    int position;
    if (octet) {
        position = 2 - editor.horizontal.index % 3;
        group = editor.horizontal.index / 3;
    } else {
        position = 16 - editor.horizontal.index;
        group = 4;
    }
    if (movement & 1) {
        PlaySystemSound(kMenuMove);
        if (octet) {
            editor.vertical.index = 9 - (address[group] / DecimalPlace(position)) % 10;
        } else {
            editor.vertical.index = 9 - (port / DecimalPlace(position)) % 10;
        }
    } else if (movement & 2) {
        PlaySystemSound(kMenuMove);
        if (octet) {
            SetDigit<3>(address[group], position, editor);
        } else {
            SetDigit<5>(port, position, editor);
        }
    } else if (MenuCounters()->buttons[0] == 1) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuConfirm);
        return kDialogAccepted;
    } else if (MenuCounters()->buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuCancel);
        return kDialogCanceled;
    }
    return kDialogWaiting;
}
