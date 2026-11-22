#include <SDL_syswm.h>
#include "resources.h"
#include "window_icon.h"

void Plat_SetWindowIcon(SDL_Window *window)
{
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_WINDOWS) {
        return;
    }

    HINSTANCE module = GetModuleHandle(NULL);
    HICON largeIcon = LoadIcon(module, MAKEINTRESOURCE(IDI_APP_ICON));
    HICON smallIcon = LoadImage(module, MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON,
                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    if (largeIcon != NULL) {
        SendMessage(info.info.win.window, WM_SETICON, ICON_BIG, (LPARAM)largeIcon);
    }
    if (smallIcon != NULL) {
        SendMessage(info.info.win.window, WM_SETICON, ICON_SMALL, (LPARAM)smallIcon);
    }
}
