#pragma once
#include "WickedEngine.h"
#include <array>
#include <stdexcept>
namespace runtime {
// One descriptor pair per layer. The high bit marks an opted-in material.
struct SurfaceLayers {
    std::array<wi::Resource,8> resources;
    void bind(wi::scene::MaterialComponent& material, const std::array<std::string,4>& names, bool packed = false) {
        if (packed) material.SetOcclusionEnabled_Primary(true);
        uint32_t pair[4]{};
        for (unsigned i=0;i<8;++i) {
            const auto path=names[i/2]+(packed ? (i%2?"-NormalRA.png":"-ColorHeight.png") : (i%2?"-nor_gl.jpg":"-Diffuse.jpg"));
            auto& r=resources[i];
            r=wi::resourcemanager::Load(path);
            if (!r.IsValid() || !r.GetTexture().IsValid()) throw std::runtime_error("Missing texture: "+path);
            const int index=wi::graphics::GetDevice()->GetDescriptorIndex(&r.GetTexture(),wi::graphics::SubresourceType::SRV);
            if(index<0 || index>=32768) throw std::runtime_error("Surface descriptor out of range");
            pair[i/2]|=uint32_t(index)<<(16*(i%2));
        }
        material.userdata={pair[0]|0x80000000u,pair[1],pair[2],pair[3]};
        material.SetDirty();
    }
};
}

