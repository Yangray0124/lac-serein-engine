#pragma once
#include "WickedEngine.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace runtime
{
using namespace DirectX;
struct Terrain
{
    int n = 0;
    int count = 0;
    float peak = 0;
    wi::ecs::Entity meshID{}, materialID{};
    std::vector<uint32_t> colors;
    void create(wi::scene::Scene &scene, const std::string &path)
    {
        std::ifstream in(path, std::ios::binary);
        in.exceptions(std::ios::badbit | std::ios::failbit);
        struct Header
        {
            char magic[4];
            uint32_t size;
            float span;
        } header;
        in.read(reinterpret_cast<char *>(&header), sizeof(header));
        if (memcmp(header.magic, "ALP1", 4) || header.size < 2 || header.size > 4096 || !std::isfinite(header.span) ||
            header.span <= 0)
            throw std::runtime_error("Invalid ALP1 header: " + path);
        n = int(header.size);
        count = n * n;
        std::vector<float> heights(count);
        colors.resize(count);
        in.read(reinterpret_cast<char *>(heights.data()), count * sizeof(float));
        in.read(reinterpret_cast<char *>(colors.data()), count * sizeof(uint32_t));
        peak = *std::max_element(heights.begin(), heights.end());
        materialID = scene.Entity_CreateMaterial("Terrain");
        auto &mat = *scene.materials.GetComponent(materialID);
        mat.SetUseVertexColors(true);
        mat.SetRoughness(0.94f);
        mat.SetDoubleSided(false);
        meshID = scene.Entity_CreateMesh("Terrain");
        auto &mesh = *scene.meshes.GetComponent(meshID);
        mesh.vertex_positions.resize(count);
        mesh.vertex_normals.resize(count);
        mesh.vertex_uvset_0.resize(count);
        mesh.vertex_tangents.resize(count);
        mesh.vertex_colors.assign(colors.begin(), colors.end());
        mesh.indices.reserve(6 * (n - 1) * (n - 1));
        const float step = header.span / (n - 1);
        for (int row = 0; row < n; row++)
            for (int x = 0; x < n; x++)
            {
                const int i = row * n + x;
                mesh.vertex_positions[i] = {x * step - header.span * 0.5f, heights[i], header.span * 0.5f - row * step};
                mesh.vertex_uvset_0[i] = {float(x) / (n - 1), float(row) / (n - 1)};
                float dx = heights[i + (x < n - 1)] - heights[i - (x > 0)];
                float dz = heights[i - n * (row > 0)] - heights[i + n * (row < n - 1)];
                XMStoreFloat3(&mesh.vertex_normals[i], XMVector3Normalize(XMVectorSet(-dx, 2 * step, -dz, 0)));
                XMStoreFloat4(&mesh.vertex_tangents[i],
                              XMVectorSetW(XMVector3Normalize(XMVectorSet(2 * step, dx, 0, 0)), 1));
                if (row == n - 1 || x == n - 1)
                    continue;
                const uint32_t a = i, b = i + 1, c = i + n, d = i + n + 1;
                for (auto k : {a, c, b, b, c, d})
                    mesh.indices.push_back(k);
            }
        mesh.subsets.resize(1);
        mesh.subsets[0].materialID = materialID;
        mesh.subsets[0].indexCount = uint32_t(mesh.indices.size());
        mesh.CreateRenderData();
        auto obj = scene.Entity_CreateObject("Terrain");
        scene.objects.GetComponent(obj)->meshID = meshID;
    }
    // TRI1: little-endian Y-up positions, RGBA8, clockwise triangle list.
    void createIndexed(wi::scene::Scene &scene, const std::string &path)
    {
        std::ifstream in(path, std::ios::binary);
        in.exceptions(std::ios::badbit | std::ios::failbit);
        struct Header { char magic[4]; uint32_t vertices, indices; float span; } header;
        in.read(reinterpret_cast<char*>(&header), sizeof(header));
        if (memcmp(header.magic, "TRI1", 4) || !header.vertices || header.vertices > 16777216 ||
            !header.indices || header.indices > 100663296 || header.indices%3 ||
            !std::isfinite(header.span) || header.span <= 0)
            throw std::runtime_error("Invalid indexed terrain: "+path);
        count = int(header.vertices);
        materialID = scene.Entity_CreateMaterial("Terrain");
        auto &mat = *scene.materials.GetComponent(materialID);
        mat.SetUseVertexColors(true);
        mat.SetRoughness(.94f);
        mat.SetCastShadow(true);
        meshID = scene.Entity_CreateMesh("Terrain");
        auto &mesh = *scene.meshes.GetComponent(meshID);
        mesh.SetQuantizedPositionsDisabled(true);
        auto &pos = mesh.vertex_positions;
        pos.resize(count);
        colors.resize(count);
        mesh.indices.resize(header.indices);
        in.read(reinterpret_cast<char*>(pos.data()),count*sizeof(XMFLOAT3));
        in.read(reinterpret_cast<char*>(colors.data()),count*sizeof(uint32_t));
        in.read(reinterpret_cast<char*>(mesh.indices.data()),header.indices*sizeof(uint32_t));
        mesh.vertex_colors.assign(colors.begin(), colors.end());
        mesh.vertex_normals.resize(count, XMFLOAT3{0,0,0});
        mesh.vertex_tangents.resize(count);
        mesh.vertex_uvset_0.resize(count);
        for (size_t t=0; t<mesh.indices.size(); t+=3) {
            auto ids=mesh.indices.data()+t;
            if(std::max({ids[0],ids[1],ids[2]})>=header.vertices)
                throw std::runtime_error("Terrain index out of range");
            auto a=XMLoadFloat3(&pos[ids[0]]);
            auto face=XMVector3Cross(XMLoadFloat3(&pos[ids[2]])-a,XMLoadFloat3(&pos[ids[1]])-a);
            if(!(XMVectorGetY(face)>0)) throw std::runtime_error("Invalid terrain winding");
            for(int k=0;k<3;k++) {
                auto &normal=mesh.vertex_normals[ids[k]];
                XMStoreFloat3(&normal,XMLoadFloat3(&normal)+face);
            }
        }
        peak=pos[0].y;
        for(int i=0;i<count;i++) {
            peak=std::max(peak,pos[i].y);
            auto &normal=mesh.vertex_normals[i];
            XMStoreFloat3(&normal,XMVector3Normalize(XMLoadFloat3(&normal)));
            auto tangent=XMVector3Normalize(XMVectorSet(normal.y,-normal.x,0,0));
            XMStoreFloat4(&mesh.vertex_tangents[i],XMVectorSetW(tangent,1));
            mesh.vertex_uvset_0[i]={.5f+pos[i].x/header.span,.5f-pos[i].z/header.span};
        }
        mesh.subsets.resize(1);
        mesh.subsets[0].materialID=materialID;
        mesh.subsets[0].indexCount=header.indices;
        mesh.CreateRenderData();
        auto obj=scene.Entity_CreateObject("Terrain");
        scene.objects.GetComponent(obj)->meshID=meshID;
    }
    void heightView(wi::scene::Scene &scene, bool enabled)
    {
        auto &mesh = *scene.meshes.GetComponent(meshID);
        auto &mat = *scene.materials.GetComponent(materialID);
        mat.shaderType =
            enabled ? wi::scene::MaterialComponent::SHADERTYPE_UNLIT : wi::scene::MaterialComponent::SHADERTYPE_PBR;
        mat.SetDirty();
        for (int i = 0; i < count; i++)
        {
            float t = std::clamp(mesh.vertex_positions[i].y / std::max(peak, 0.001f), 0.f, 1.f);
            mesh.vertex_colors[i] =
                enabled ? wi::Color::fromFloat3({t, 0.16f + t * 0.65f, 0.36f * (1 - t)}).rgba : colors[i];
        }
        mesh.CreateRenderData();
    }
};
} // namespace runtime
