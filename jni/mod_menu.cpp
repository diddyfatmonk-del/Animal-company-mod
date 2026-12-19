// Native state/controller for the Animal Company menu.
// This library intentionally contains menu state only. It does not hook game
// memory, bypass anti-cheat, or draw an overlay by itself; a Java/Kotlin UI
// layer must call these JNI methods and render the menu.
#include <jni.h>
#include <android/log.h>
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

#define LOG_TAG "AnimalMenu"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace {
struct MenuItem {
    std::string name;
    std::string icon;
    bool enabled = false;
};

class AnimalModMenu {
public:
    void init() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (items_.empty()) {
            addLocked("Item Launcher", "🚀");
            addLocked("Speed", "⚡");
            addLocked("Low Gravity", "🪶");
            addLocked("ESP", "👁");
        }
        visible_ = false;
        open_ = false;
        previousDown_ = false;
    }

    void touch(float x, float y, bool down) {
        std::lock_guard<std::mutex> lock(mutex_);
        // Tap the floating menu button to open/close the panel.
        constexpr float buttonX = 90.0f;
        constexpr float buttonY = 180.0f;
        constexpr float buttonR = 65.0f;
        const float dx = x - buttonX;
        const float dy = y - buttonY;
        const bool onButton = dx * dx + dy * dy <= buttonR * buttonR;

        if (down && !previousDown_ && onButton) {
            visible_ = !visible_;
            open_ = visible_;
            previousDown_ = down;
            return;
        }

        // Toggle a row when the user taps inside the open panel.
        if (down && !previousDown_ && visible_ && open_) {
            constexpr float left = 290.0f;
            constexpr float top = 500.0f;
            constexpr float width = 500.0f;
            constexpr float rowHeight = 112.0f;
            if (x >= left && x < left + width && y >= top) {
                const int index = static_cast<int>((y - top) / rowHeight);
                if (index >= 0 && index < static_cast<int>(items_.size())) {
                    items_[static_cast<size_t>(index)].enabled =
                        !items_[static_cast<size_t>(index)].enabled;
                }
            }
        }
        previousDown_ = down;
    }

    void toggleMenu() {
        std::lock_guard<std::mutex> lock(mutex_);
        visible_ = !visible_;
        open_ = visible_;
    }

    void setOpen(bool value) {
        std::lock_guard<std::mutex> lock(mutex_);
        open_ = value;
        visible_ = true;
    }

    void add(const std::string& name, const std::string& icon) {
        std::lock_guard<std::mutex> lock(mutex_);
        addLocked(name, icon);
    }

    int getToggle(int index) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (index < 0 || index >= static_cast<int>(items_.size())) return -1;
        return items_[static_cast<size_t>(index)].enabled ? 1 : 0;
    }

    void setToggle(int index, bool value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (index < 0 || index >= static_cast<int>(items_.size())) return;
        items_[static_cast<size_t>(index)].enabled = value;
    }

    int count() {
        std::lock_guard<std::mutex> lock(mutex_);
        return static_cast<int>(items_.size());
    }

    void dispose() {
        std::lock_guard<std::mutex> lock(mutex_);
        items_.clear();
        visible_ = false;
        open_ = false;
        previousDown_ = false;
    }

private:
    void addLocked(const std::string& name, const std::string& icon) {
        if (items_.size() >= 20 || name.empty()) return;
        items_.push_back(MenuItem{name, icon, false});
    }

    std::mutex mutex_;
    std::vector<MenuItem> items_;
    bool visible_ = false;
    bool open_ = false;
    bool previousDown_ = false;
};

AnimalModMenu g_menu;
} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1native_1init(JNIEnv*, jobject) {
    g_menu.init();
    LOGI("Native menu state initialized");
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1touch(
        JNIEnv*, jobject, jfloat x, jfloat y, jboolean down) {
    g_menu.touch(x, y, down == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1render(JNIEnv*, jobject) {
    // Rendering belongs to the Java/Kotlin UI layer. Kept for JNI compatibility.
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1toggle(JNIEnv*, jobject) {
    g_menu.toggleMenu();
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1setMenuOpen(
        JNIEnv*, jobject, jboolean open) {
    g_menu.setOpen(open == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1addToggle(
        JNIEnv* env, jobject, jstring nameJ, jstring iconJ) {
    if (nameJ == nullptr) return;
    const char* name = env->GetStringUTFChars(nameJ, nullptr);
    if (name == nullptr) return;
    std::string icon;
    if (iconJ != nullptr) {
        const char* value = env->GetStringUTFChars(iconJ, nullptr);
        if (value != nullptr) {
            icon = value;
            env->ReleaseStringUTFChars(iconJ, value);
        }
    }
    g_menu.add(name, icon);
    env->ReleaseStringUTFChars(nameJ, name);
}

JNIEXPORT jint JNICALL
Java_com_animalcompany_modmenu_ModMenu_1getToggle(JNIEnv*, jobject, jint index) {
    return static_cast<jint>(g_menu.getToggle(index));
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1setToggle(
        JNIEnv*, jobject, jint index, jboolean value) {
    g_menu.setToggle(index, value == JNI_TRUE);
}

JNIEXPORT jint JNICALL
Java_com_animalcompany_modmenu_ModMenu_1getCount(JNIEnv*, jobject) {
    return static_cast<jint>(g_menu.count());
}

JNIEXPORT void JNICALL
Java_com_animalcompany_modmenu_ModMenu_1dispose(JNIEnv*, jobject) {
    g_menu.dispose();
}

} // extern "C"
