//
// Created by Alienso on 16.4.2024.
//

#ifndef INC_3DTEST_ASSETMANAGER_H
#define INC_3DTEST_ASSETMANAGER_H

#include <unordered_map>
#include <iostream>

template <typename T>
class AssetManager {
public:

    AssetManager() = default;
    ~AssetManager(){
        for (auto &asset : assetsMap){
            delete asset.second;
        }
    }

    [[nodiscard]] T* getAsset(unsigned int id){
        if (assetsMap.find(id) == assetsMap.end()) {
            std::cout << "Asset " << id << " not loaded in memory!\n";
            exit(1);
        }
        return assetsMap[id];
    }

    //Same as getAsset, but returns nullptr if there is no such asset
    [[nodiscard]] T* findAsset(unsigned int id) const {
        auto it = assetsMap.find(id);
        return it != assetsMap.end() ? it->second : nullptr;
    }

    template<typename... Args>
    [[maybe_unused]] T* createAsset(Args&&... args){
        T* asset = new T(args...);
        if (assetsMap.find(asset->ID) != assetsMap.end()) {
            std::cerr << "Duplicate assetID: " << asset->ID << '\n';
            exit(1);
        }
        assetsMap[asset->ID] = asset;
        return asset;
    }

private:
    std::unordered_map<unsigned int, T*> assetsMap;
};

#endif //INC_3DTEST_ASSETMANAGER_H
