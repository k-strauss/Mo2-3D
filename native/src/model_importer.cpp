#include "mo2/assets/model_importer.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>
#include <unordered_map>
#include <functional>

#ifdef MO2_HAS_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#endif

namespace mo2 {
namespace {

std::string lowercase_extension(const std::filesystem::path& path) {
    std::string ext=path.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),
        [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
    return ext;
}

bool parse_obj_index(const std::string& token, std::size_t vertex_count,
                     std::size_t& result) {
    const auto slash=token.find('/');
    const std::string_view first(token.data(),slash==std::string::npos?token.size():slash);
    if(first.empty()) return false;
    long long raw=0;
    try {
        std::size_t used=0;
        raw=std::stoll(std::string(first),&used);
        if(used!=first.size() || raw==0) return false;
    } catch(...) { return false; }
    const long long resolved=raw>0 ? raw-1 : static_cast<long long>(vertex_count)+raw;
    if(resolved<0 || static_cast<unsigned long long>(resolved)>=vertex_count) return false;
    result=static_cast<std::size_t>(resolved);
    return true;
}

ModelImportResult import_obj(const std::filesystem::path& path) {
    ModelImportResult result;
    result.format="obj";
    std::ifstream input(path);
    if(!input) { result.error="Impossible d'ouvrir le fichier OBJ."; return result; }

    struct Position { float x,y,z,r,g,b,a; };
    std::vector<Position> positions;
    MeshData mesh;
    std::string line;
    std::size_t line_number=0;

    while(std::getline(input,line)) {
        ++line_number;
        const auto comment=line.find('#');
        if(comment!=std::string::npos) line.resize(comment);
        std::istringstream row(line);
        std::string kind;
        if(!(row>>kind)) continue;
        if(kind=="v") {
            Position p{0,0,0,1,1,1,1};
            if(!(row>>p.x>>p.y>>p.z) ||
               !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
                result.error="Sommet OBJ invalide à la ligne "+std::to_string(line_number)+".";
                return result;
            }
            // Optional per-vertex RGB(A), used when present.
            float r=0,g=0,b=0,a=1;
            if(row>>r>>g>>b) {
                p.r=r; p.g=g; p.b=b;
                if(row>>a) p.a=a;
            }
            positions.push_back(p);
        } else if(kind=="f") {
            std::vector<std::size_t> face;
            std::string token;
            while(row>>token) {
                std::size_t index=0;
                if(!parse_obj_index(token,positions.size(),index)) {
                    result.error="Indice OBJ invalide à la ligne "+std::to_string(line_number)+".";
                    return result;
                }
                face.push_back(index);
            }
            if(face.size()<3) {
                result.error="Face OBJ invalide à la ligne "+std::to_string(line_number)+".";
                return result;
            }
            // Triangulation en éventail pour les polygones convexes.
            for(std::size_t i=1;i+1<face.size();++i) {
                for(const auto index : {face[0],face[i],face[i+1]}) {
                    if(mesh.vertices.size()>=std::numeric_limits<std::uint32_t>::max()) {
                        result.error="Le maillage OBJ contient trop de sommets.";
                        return result;
                    }
                    const auto& p=positions[index];
                    RenderVertex v;
                    v.position[0]=p.x; v.position[1]=p.y; v.position[2]=p.z;
                    v.color[0]=p.r; v.color[1]=p.g; v.color[2]=p.b; v.color[3]=p.a;
                    mesh.vertices.push_back(v);
                    mesh.indices.push_back(static_cast<std::uint32_t>(mesh.vertices.size()-1));
                }
            }
        }
    }

    if(!is_valid_mesh(mesh)) {
        result.error="Le fichier OBJ ne contient aucun maillage triangulable valide.";
        return result;
    }
    result.meshes.push_back(std::move(mesh));
    return result;
}

#ifdef MO2_HAS_ASSIMP
ModelImportResult import_assimp(const std::filesystem::path& path) {
    ModelImportResult result;
    result.format=lowercase_extension(path).substr(1);
    Assimp::Importer importer;
    const aiScene* scene=importer.ReadFile(path.string(),
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_ImproveCacheLocality | aiProcess_GenSmoothNormals |
        aiProcess_ValidateDataStructure);
    if(!scene || !scene->HasMeshes()) {
        result.error=std::string("Échec du décodage du modèle : ")+importer.GetErrorString();
        return result;
    }
    result.meshes.reserve(scene->mNumMeshes);
    std::unordered_map<std::string,std::uint32_t> bone_indices;
    std::vector<aiMatrix4x4> inverse_bind;
    for(unsigned int mesh_index=0;mesh_index<scene->mNumMeshes;++mesh_index) {
        const aiMesh* source=scene->mMeshes[mesh_index];
        if(!source || !source->HasPositions()) continue;
        MeshData mesh;
        mesh.vertices.reserve(source->mNumVertices);
        for(unsigned int i=0;i<source->mNumVertices;++i) {
            RenderVertex vertex;
            const auto& p=source->mVertices[i];
            vertex.position[0]=p.x; vertex.position[1]=p.y; vertex.position[2]=p.z;
            if(source->HasNormals()) {
                vertex.normal[0]=source->mNormals[i].x;
                vertex.normal[1]=source->mNormals[i].y;
                vertex.normal[2]=source->mNormals[i].z;
            }
            if(source->HasTextureCoords(0)) {
                vertex.uv[0]=source->mTextureCoords[0][i].x;
                vertex.uv[1]=source->mTextureCoords[0][i].y;
            }
            if(source->HasVertexColors(0)) {
                const auto& color=source->mColors[0][i];
                vertex.color[0]=color.r; vertex.color[1]=color.g;
                vertex.color[2]=color.b; vertex.color[3]=color.a;
            }
            mesh.vertices.push_back(vertex);
        }
        for(unsigned int bone_index=0;bone_index<source->mNumBones;++bone_index) {
            const aiBone* source_bone=source->mBones[bone_index];
            if(!source_bone) continue;
            const std::string name=source_bone->mName.C_Str();
            auto found=bone_indices.find(name);
            std::uint32_t index=0;
            if(found==bone_indices.end()) {
                if(result.skeleton.bones.size()>=256) continue;
                index=static_cast<std::uint32_t>(result.skeleton.bones.size());
                bone_indices.emplace(name,index);
                Bone bone; bone.name=name;
                result.skeleton.bones.push_back(bone);
                inverse_bind.push_back(source_bone->mOffsetMatrix);
            } else index=found->second;
            for(unsigned int weight_index=0;weight_index<source_bone->mNumWeights;++weight_index) {
                const auto& weight=source_bone->mWeights[weight_index];
                if(weight.mVertexId>=mesh.vertices.size()||!std::isfinite(weight.mWeight)||weight.mWeight<=0.0F) continue;
                auto& vertex=mesh.vertices[weight.mVertexId];
                int slot=-1;
                for(int s=0;s<4;++s) if(vertex.bone_weights[s]<=0.0F){slot=s;break;}
                if(slot<0) {
                    slot=0;
                    for(int s=1;s<4;++s) if(vertex.bone_weights[s]<vertex.bone_weights[slot]) slot=s;
                    if(vertex.bone_weights[slot]>=weight.mWeight) continue;
                }
                vertex.bone_indices[slot]=static_cast<std::uint16_t>(index);
                vertex.bone_weights[slot]=weight.mWeight;
            }
        }
        for(auto& vertex:mesh.vertices) {
            float total=0.0F; for(float weight:vertex.bone_weights) total+=weight;
            if(total>0.0F) for(float& weight:vertex.bone_weights) weight/=total;
        }
        for(unsigned int face_index=0;face_index<source->mNumFaces;++face_index) {
            const aiFace& face=source->mFaces[face_index];
            if(face.mNumIndices!=3) continue;
            for(unsigned int j=0;j<3;++j) mesh.indices.push_back(face.mIndices[j]);
        }
        if(is_valid_mesh(mesh)) result.meshes.push_back(std::move(mesh));
    }

    auto to_mat4=[](const aiMatrix4x4& a) {
        Mat4 m{};
        m.at(0,0)=a.a1;m.at(0,1)=a.a2;m.at(0,2)=a.a3;m.at(0,3)=a.a4;
        m.at(1,0)=a.b1;m.at(1,1)=a.b2;m.at(1,2)=a.b3;m.at(1,3)=a.b4;
        m.at(2,0)=a.c1;m.at(2,1)=a.c2;m.at(2,2)=a.c3;m.at(2,3)=a.c4;
        m.at(3,0)=a.d1;m.at(3,1)=a.d2;m.at(3,2)=a.d3;m.at(3,3)=a.d4;
        return m;
    };
    if(!result.skeleton.bones.empty()) {
        for(std::size_t i=0;i<result.skeleton.bones.size();++i)
            result.skeleton.bones[i].inverse_bind_matrix=to_mat4(inverse_bind[i]);
        std::function<void(const aiNode*,int)> visit=[&](const aiNode* node,int nearest_parent) {
            if(!node) return;
            int current_parent=nearest_parent;
            const auto it=bone_indices.find(node->mName.C_Str());
            if(it!=bone_indices.end()) {
                const auto index=it->second;
                auto& bone=result.skeleton.bones[index];
                bone.parent_index=nearest_parent;
                aiVector3D scale,position; aiQuaternion rotation;
                node->mTransformation.Decompose(scale,rotation,position);
                bone.bind_translation={position.x,position.y,position.z};
                bone.bind_rotation={rotation.x,rotation.y,rotation.z,rotation.w};
                bone.bind_scale={scale.x,scale.y,scale.z};
                current_parent=static_cast<int>(index);
            }
            for(unsigned int child=0;child<node->mNumChildren;++child)
                visit(node->mChildren[child],current_parent);
        };
        visit(scene->mRootNode,-1);
    }
    for(unsigned int animation_index=0;animation_index<scene->mNumAnimations;++animation_index) {
        const aiAnimation* source=scene->mAnimations[animation_index];
        if(!source) continue;
        AnimationClip clip;
        clip.name=source->mName.length?source->mName.C_Str():"Animation_"+std::to_string(animation_index);
        clip.duration_ticks=source->mDuration;
        clip.ticks_per_second=source->mTicksPerSecond>0.0?source->mTicksPerSecond:25.0;
        for(unsigned int channel_index=0;channel_index<source->mNumChannels;++channel_index) {
            const aiNodeAnim* channel=source->mChannels[channel_index];
            if(!channel) continue;
            const auto found=bone_indices.find(channel->mNodeName.C_Str());
            if(found==bone_indices.end()) continue;
            BoneAnimationTrack track; track.bone_index=found->second;
            for(unsigned int k=0;k<channel->mNumPositionKeys;++k) {
                const auto& key=channel->mPositionKeys[k];
                track.translations.push_back({key.mTime,{key.mValue.x,key.mValue.y,key.mValue.z}});
            }
            for(unsigned int k=0;k<channel->mNumRotationKeys;++k) {
                const auto& key=channel->mRotationKeys[k];
                track.rotations.push_back({key.mTime,{key.mValue.x,key.mValue.y,key.mValue.z,key.mValue.w}});
            }
            for(unsigned int k=0;k<channel->mNumScalingKeys;++k) {
                const auto& key=channel->mScalingKeys[k];
                track.scales.push_back({key.mTime,{key.mValue.x,key.mValue.y,key.mValue.z}});
            }
            clip.tracks.push_back(std::move(track));
        }
        if(clip.valid(result.skeleton.bones.size())) result.animations.push_back(std::move(clip));
    }
    if(result.meshes.empty()) result.error="Le modèle ne contient aucun maillage triangulé exploitable.";
    return result;
}
#endif

} // namespace

bool model_format_supported(const std::filesystem::path& path) noexcept {
    const auto ext=lowercase_extension(path);
    return ext==".obj" || ext==".gltf" || ext==".glb" || ext==".fbx";
}

bool model_format_requires_assimp(const std::filesystem::path& path) noexcept {
    const auto ext=lowercase_extension(path);
    return ext==".gltf" || ext==".glb" || ext==".fbx";
}

ModelImportResult import_model(const std::filesystem::path& path) {
    if(!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path)) {
        ModelImportResult result;
        result.format=lowercase_extension(path);
        result.error="Fichier modèle introuvable.";
        return result;
    }
    const auto ext=lowercase_extension(path);
    if(ext==".obj") return import_obj(path);
#ifdef MO2_HAS_ASSIMP
    if(ext==".gltf" || ext==".glb" || ext==".fbx") return import_assimp(path);
#else
    if(ext==".gltf" || ext==".glb" || ext==".fbx") {
        ModelImportResult result;
        result.format=ext.substr(1);
        result.error="Ce format nécessite Assimp. Configurez Mo2-3D avec MO2_ENABLE_ASSIMP=ON et Assimp installé.";
        return result;
    }
#endif
    ModelImportResult result;
    result.format=ext;
    result.error="Format de modèle non pris en charge. Formats acceptés : OBJ, glTF, GLB, FBX.";
    return result;
}

} // namespace mo2
