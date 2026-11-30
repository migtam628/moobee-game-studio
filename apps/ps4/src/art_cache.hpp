#pragma once
#include "artwork.hpp"
#include <vector>
namespace moobee {
class ArtCache {
 struct Entry {std::string id;Artwork art;};
 std::vector<Entry> entries;
public:
 bool get(const std::string& id,Artwork& result)const{for(const auto& e:entries)if(e.id==id){result=e.art;return true;}return false;}
 void put(const std::string& id,const Artwork& art){if(id.empty()||!art.width||!art.height||art.width>256||art.height>256||art.rgba.size()!=size_t(art.width)*art.height*4)return;for(auto& e:entries)if(e.id==id){e.art=art;return;}if(entries.size()>=4)entries.erase(entries.begin());entries.push_back({id,art});}
 void clear(){entries.clear();}
};
}
