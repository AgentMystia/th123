#include "input/profile.h"
#include "io/file.h"

bool PlayerProfile::Save(const char* name) {
    std::string path;
    if (name) {
        path = name;
        file_name = name;
    } else {
        if (file_name == "") {
            return false;
        }
        path = file_name;
    }
    UpdateDisplayName();
    path = "profile/" + path;

    CFileWriter writer(path.c_str());
    if (!writer.IsOpen()) {
        return false;
    }
    writer.Write(&keyboard, sizeof(keyboard));
    writer.Write(&gamepad, sizeof(gamepad));
    writer.Write(&controller.control_option, sizeof(controller.control_option));
    writer.Write(&selected_device, sizeof(selected_device));

    for (int character = 0; character < kCharacters; ++character) {
        for (int slot = 0; slot < kDeckSlots; ++slot) {
            CardDeck& deck = decks[character][slot];
            unsigned char count = static_cast<unsigned char>(deck.size());
            writer.Write(&count, sizeof(count));
            for (int i = 0; i < count; ++i) {
                writer.Write(&deck.at(i), sizeof(CardDeck::value_type));
            }
        }
    }
    return true;
}

bool PlayerProfile::Load(const char* name) {
    std::string path = name;
    path = "profile/" + path;
    CFileReader reader(path.c_str());
    if (!reader.IsOpen()) {
        return false;
    }
    file_name = name;
    UpdateDisplayName();

    reader.Read(&keyboard, sizeof(keyboard));
    reader.Read(&gamepad, sizeof(gamepad));
    reader.Read(&controller.control_option, sizeof(controller.control_option));
    reader.Read(&selected_device, sizeof(selected_device));

    for (int character = 0; character < kCharacters; ++character) {
        for (int slot = 0; slot < kDeckSlots; ++slot) {
            unsigned char count;
            reader.Read(&count, sizeof(count));
            decks[character][slot].clear();
            for (int i = 0; i < count; ++i) {
                decks[character][slot].push_back(0);
                reader.Read(&decks[character][slot].back(), sizeof(CardDeck::value_type));
            }
        }
    }
    return true;
}

bool PlayerProfile::Reload() {
    // Load updates file_name, so the argument must outlive that assignment.
    std::string name = file_name;
    return Load(name.c_str());
}
