#pragma once

#include "profile/ProxyEntity.hpp"

class ProfileEditor {
public:
    virtual void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &ent) = 0;

    virtual bool onEnd() = 0;
};
