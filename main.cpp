#include <windows.h>
#include <string>

using namespace std;

// ==================== DSA: DOUBLY LINKED LIST ====================
struct PageNode {
    string url;
    PageNode* prev;
    PageNode* next;
    PageNode(const string& u) : url(u), prev(nullptr), next(nullptr) {}
};

// ==================== DSA: STACK ====================
struct ClosedTabNode {
    string url;
    ClosedTabNode* next;
    ClosedTabNode(const string& u, ClosedTabNode* n) : url(u), next(n) {}
};

class ClosedTabStack {
private:
    ClosedTabNode* top;

public:
    ClosedTabStack() : top(nullptr) {}
    ~ClosedTabStack() {
        while (!isEmpty()) pop();
    }

    bool isEmpty() const { return top == nullptr; }

    void push(const string& url) {
        top = new ClosedTabNode(url, top);
    }

    string pop() {
        if (isEmpty()) return "";
        string url = top->url;
        ClosedTabNode* temp = top;
        top = top->next;
        delete temp;
        return url;
    }

    string getStackText() const {
        if (isEmpty()) return "(Stack is empty)";
        string out = "";
        ClosedTabNode* curr = top;
        int idx = 1;
        while (curr) {
            out += to_string(idx++) + ". " + curr->url + "\r\n";
            curr = curr->next;
        }
        return out;
    }
};

// ==================== BROWSER HISTORY ENGINE ====================
class BrowserHistory {
private:
    PageNode* current;
    ClosedTabStack closedTabs;

    void clearForwardHistory() {
        PageNode* node = current ? current->next : nullptr;
        while (node) {
            PageNode* nextNode = node->next;
            delete node;
            node = nextNode;
        }
        if (current) current->next = nullptr;
    }

public:
    BrowserHistory(const string& homepage) {
        current = new PageNode(homepage);
    }

    ~BrowserHistory() {
        if (!current) return;
        while (current->prev) current = current->prev;
        while (current) {
            PageNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
    }

    string visit(const string& url) {
        if (url.empty()) return "Please enter a URL first.";
        if (!current) {
            current = new PageNode(url);
            return "Opened: " + url;
        }
        clearForwardHistory();
        PageNode* newPage = new PageNode(url);
        newPage->prev = current;
        current->next = newPage;
        current = newPage;
        return "Visited: " + url;
    }

    string back() {
        if (current && current->prev) {
            current = current->prev;
            return "Moved Back to: " + current->url;
        }
        return "No previous page.";
    }

    string forward() {
        if (current && current->next) {
            current = current->next;
            return "Moved Forward to: " + current->url;
        }
        return "No forward page.";
    }

    string closeCurrentPage() {
        if (!current) return "No open page to close.";
        string closedUrl = current->url;
        closedTabs.push(closedUrl);

        if (current->prev) {
            PageNode* old = current;
            current = current->prev;
            current->next = nullptr;
            delete old;
        } else if (current->next) {
            PageNode* old = current;
            current = current->next;
            current->prev = nullptr;
            delete old;
        } else {
            delete current;
            current = nullptr;
        }
        return "Closed: " + closedUrl;
    }

    string reopenClosedTab() {
        if (closedTabs.isEmpty()) return "No closed tabs in stack.";
        string url = closedTabs.pop();
        if (!current) {
            current = new PageNode(url);
        } else {
            clearForwardHistory();
            PageNode* newPage = new PageNode(url);
            newPage->prev = current;
            current->next = newPage;
            current = newPage;
        }
        return "Reopened: " + url;
    }

    string getCurrentUrl() const {
        return current ? current->url : "(No open page)";
    }

    string getHistoryText() const {
        if (!current) return "(History is empty)";
        PageNode* head = current;
        while (head->prev) head = head->prev;

        string out = "";
        while (head) {
            if (head == current) {
                out += ">> [CURRENT] " + head->url + "\r\n";
            } else {
                out += "    " + head->url + "\r\n";
            }
            head = head->next;
        }
        return out;
    }

    string getClosedStackText() const {
        return closedTabs.getStackText();
    }
};

// ==================== WIN32 GUI CONTROLS ====================
#define ID_BTN_BACK     101
#define ID_BTN_FORWARD  102
#define ID_EDIT_URL     103
#define ID_BTN_VISIT    104
#define ID_BTN_CLOSE    105
#define ID_BTN_REOPEN   106

BrowserHistory browser("https://example.com");

HWND hEditUrl, hLblCurrent, hLblStatus, hBoxHistory, hBoxStack;

void RefreshUI(const string& statusMsg) {
    SetWindowTextA(hLblCurrent, ("Current Page: " + browser.getCurrentUrl()).c_str());
    SetWindowTextA(hLblStatus, ("Status: " + statusMsg).c_str());
    SetWindowTextA(hBoxHistory, browser.getHistoryText().c_str());
    SetWindowTextA(hBoxStack, browser.getClosedStackText().c_str());
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            HFONT hFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            // Navigation row
            HWND hBack = CreateWindowA("BUTTON", "<- Back", WS_VISIBLE | WS_CHILD,
                                       20, 20, 85, 32, hwnd, (HMENU)ID_BTN_BACK, NULL, NULL);
            HWND hFwd  = CreateWindowA("BUTTON", "Forward ->", WS_VISIBLE | WS_CHILD,
                                       115, 20, 95, 32, hwnd, (HMENU)ID_BTN_FORWARD, NULL, NULL);
            hEditUrl   = CreateWindowA("EDIT", "https://google.com", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                                       220, 20, 320, 32, hwnd, (HMENU)ID_EDIT_URL, NULL, NULL);
            HWND hVis  = CreateWindowA("BUTTON", "Visit", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                                       550, 20, 80, 32, hwnd, (HMENU)ID_BTN_VISIT, NULL, NULL);

            // Tab actions row
            HWND hClose  = CreateWindowA("BUTTON", "Close Current Tab", WS_VISIBLE | WS_CHILD,
                                         20, 65, 160, 32, hwnd, (HMENU)ID_BTN_CLOSE, NULL, NULL);
            HWND hReopen = CreateWindowA("BUTTON", "Reopen Closed Tab (Pop Stack)", WS_VISIBLE | WS_CHILD,
                                         190, 65, 230, 32, hwnd, (HMENU)ID_BTN_REOPEN, NULL, NULL);

            // Current URL & Status labels
            hLblCurrent = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD,
                                        20, 110, 610, 25, hwnd, NULL, NULL, NULL);
            hLblStatus  = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD,
                                        20, 140, 610, 25, hwnd, NULL, NULL, NULL);

            // Headers for Doubly Linked List & Stack panels
            HWND hHdr1 = CreateWindowA("STATIC", "Doubly Linked List (Browsing History):", WS_VISIBLE | WS_CHILD,
                                       20, 175, 300, 22, hwnd, NULL, NULL, NULL);
            HWND hHdr2 = CreateWindowA("STATIC", "Stack (Recently Closed Tabs):", WS_VISIBLE | WS_CHILD,
                                       340, 175, 290, 22, hwnd, NULL, NULL, NULL);

            // Read-only multiline boxes to visualize data structures live
            hBoxHistory = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                                        20, 200, 300, 220, hwnd, NULL, NULL, NULL);
            hBoxStack   = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                                        340, 200, 290, 220, hwnd, NULL, NULL, NULL);

            HWND controls[] = {hBack, hFwd, hEditUrl, hVis, hClose, hReopen,
                               hLblCurrent, hLblStatus, hHdr1, hHdr2, hBoxHistory, hBoxStack};
            for (HWND c : controls) {
                SendMessage(c, WM_SETFONT, (WPARAM)hFont, TRUE);
            }

            RefreshUI("Ready");
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_VISIT) {
                char buffer[512];
                GetWindowTextA(hEditUrl, buffer, sizeof(buffer));
                string msg = browser.visit(string(buffer));
                RefreshUI(msg);
            } else if (id == ID_BTN_BACK) {
                RefreshUI(browser.back());
            } else if (id == ID_BTN_FORWARD) {
                RefreshUI(browser.forward());
            } else if (id == ID_BTN_CLOSE) {
                RefreshUI(browser.closeCurrentPage());
            } else if (id == ID_BTN_REOPEN) {
                RefreshUI(browser.reopenClosedTab());
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char CLASS_NAME[] = "BrowserHistoryGUI";

    WNDCLASSA wc = {};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "Browser History Manager (Doubly Linked List + Stack)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 665, 480,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
