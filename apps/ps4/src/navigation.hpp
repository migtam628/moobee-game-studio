#pragma once
namespace moobee {
enum class Page { Home, Library, Downloads, Settings };
struct Navigation {
 Page page=Page::Home;
 bool running=true;
 void next(){page=static_cast<Page>((static_cast<int>(page)+1)%4);}
 void previous(){page=static_cast<Page>((static_cast<int>(page)+3)%4);}
 void back(){page=Page::Home;}
};
}