#include <AL.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <iostream>

///////////////
// Rig Table //
///////////////

struct RigEntry
{
    std::string name;
    std::string parent;                    // Empty for the root
    bool movable = false;
    glm::vec3 pivot = glm::vec3(0.0f);     // Only for movable parts
};

// The Rig Table from the assignment. Every parent is listed before its children: keep it this way when editing,
// because AL's parts are stored (and updated) in this order
static const std::vector<RigEntry> rigTable = {
    { "pelvis",    "" },
    { "coat",      "pelvis" },
    { "shirt",     "coat" },
    { "tie",       "coat" },
    { "buttons",   "coat" },

    // Head
    { "face",      "coat",      true, glm::vec3( 0.00f,  1.00f, -0.10f) },
    { "hair",      "face" },
    { "hat",       "face" },
    { "band",      "face" },
    { "eyewhiteL", "face" },
    { "eyewhiteR", "face" },
    { "irisL",     "eyewhiteL" },
    { "irisR",     "eyewhiteR" },
    { "pupilL",    "irisL" },
    { "pupilR",    "irisR" },

    // Arms ("L" is on the +X side)
    { "uparmL",    "coat",      true, glm::vec3( 1.28f,  0.50f, -0.36f) },
    { "uparmR",    "coat",      true, glm::vec3(-1.28f,  0.50f, -0.36f) },
    { "lowarmL",   "uparmL",    true, glm::vec3( 2.08f,  0.09f, -0.44f) },
    { "lowarmR",   "uparmR",    true, glm::vec3(-2.08f,  0.09f, -0.44f) },
    { "sleaveL",   "lowarmL" },
    { "sleaveR",   "lowarmR" },
    { "handL",     "lowarmL",   true, glm::vec3( 2.27f, -0.61f,  0.25f) },
    { "handR",     "lowarmR",   true, glm::vec3(-2.27f, -0.61f,  0.25f) },

    // Legs
    { "uplegL",    "pelvis",    true, glm::vec3( 0.42f, -1.25f, -0.05f) },
    { "uplegR",    "pelvis",    true, glm::vec3(-0.42f, -1.25f, -0.05f) },
    { "lowlegL",   "uplegL",    true, glm::vec3( 0.88f, -2.01f,  0.24f) },
    { "lowlegR",   "uplegR",    true, glm::vec3(-0.88f, -2.01f,  0.24f) },
    { "shoe1L",    "lowlegL" },
    { "shoe1R",    "lowlegR" },
    { "shoe2L",    "shoe1L" },
    { "shoe2R",    "shoe1R" },
    { "shoe3L",    "shoe1L" },
    { "shoe3R",    "shoe1R" },
    { "shoe4L",    "shoe1L" },
    { "shoe4R",    "shoe1R" },
};

//////////////
// BodyPart //
//////////////

BodyPart::BodyPart(std::unique_ptr<Mesh> mesh, BodyPart* parent, const glm::vec3& pivot, bool movable)
    : m_Mesh(std::move(mesh)), m_Parent(parent), m_Pivot(pivot), m_Movable(movable)
{
}

void BodyPart::UpdateGlobalModel()
{
    glm::mat4 parentModel = m_Parent ? m_Parent->m_GlobalModel : glm::mat4(1.0f);

    // Read from right to left: move the pivot to the origin, rotate, move it back, then follow the parent
    glm::mat4 toPivot = glm::translate(glm::mat4(1.0f), m_Pivot);
    glm::mat4 fromPivot = glm::translate(glm::mat4(1.0f), -m_Pivot);
    m_GlobalModel = parentModel * toPivot * m_LocalRotation * fromPivot;
}

////////
// AL //
////////

AL::AL(const std::string& meshesFolder)
{
    std::vector<std::unique_ptr<Mesh>> meshes = Mesh::LoadFolder(meshesFolder);

    // The meshes are loaded in alphabetical order, so take them out in the order of the Rig Table (parents first)
    for (const RigEntry& entry : rigTable)
    {
        std::unique_ptr<Mesh> partMesh;
        for (std::unique_ptr<Mesh>& mesh : meshes)
        {
            if (mesh && mesh->GetName() == entry.name)
            {
                partMesh = std::move(mesh);
                break;
            }
        }
        if (!partMesh)
        {
            std::cout << "Warning: the mesh of part '" << entry.name << "' wasn't found" << std::endl;
            continue;
        }

        BodyPart* parent = entry.parent.empty() ? nullptr : FindPart(entry.parent);
        if (!entry.parent.empty() && !parent)
        {
            std::cout << "Warning: part '" << entry.name << "' has no parent '" << entry.parent << "', it won't follow it" << std::endl;
        }

        m_Parts.push_back(std::make_unique<BodyPart>(std::move(partMesh), parent, entry.pivot, entry.movable));
    }

    for (const std::unique_ptr<Mesh>& mesh : meshes)
    {
        if (mesh)
        {
            std::cout << "Warning: mesh '" << mesh->GetName() << "' isn't in the Rig Table, it won't be drawn" << std::endl;
        }
    }
}

BodyPart* AL::FindPart(const std::string& name) const
{
    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        if (part->GetName() == name)
        {
            return part.get();
        }
    }
    return nullptr;
}

void AL::UpdateModelMatrices()
{
    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        part->UpdateGlobalModel();
    }
}

void AL::RotateJoint(BodyPart& joint, const glm::vec3& axis, float angleDegrees, bool worldAxes)
{
    glm::mat4 step = glm::rotate(glm::mat4(1.0f), glm::radians(angleDegrees), axis);
    glm::mat4 rotation = joint.GetLocalRotation();

    if (worldAxes)
    {
        // Several keys can be handled between two frames, so make sure that the parent's matrix is up to date
        UpdateModelMatrices();

        // The rotation part of the parent's global matrix (its translation is dropped)
        glm::mat4 parentRotation = glm::mat4(1.0f);
        if (joint.GetParent())
        {
            parentRotation = glm::mat4(glm::mat3(joint.GetParent()->GetGlobalModel()));
        }

        // Change of coordinate systems: express the world axis in the parent's coordinates.
        // The inverse of a rotation matrix is its transpose
        rotation = glm::transpose(parentRotation) * step * parentRotation * rotation;
    }
    else
    {
        rotation = rotation * step;
    }

    // Float errors add up over many steps, so normalize to keep it a pure rotation (without scale or shear)
    joint.SetLocalRotation(glm::mat4_cast(glm::normalize(glm::quat_cast(rotation))));
}

void AL::ResetJoints()
{
    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        part->SetLocalRotation(glm::mat4(1.0f));
    }
}

void AL::Draw(Shader& shader, const glm::mat4& viewProjection, bool wireframe) const
{
    // u_Color is multiplied by the mesh colors: white keeps them as they are, black fits the wireframe of all the meshes
    glm::vec4 color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 wireframeColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        shader.SetUniformMat4f("u_MVP", viewProjection * part->GetGlobalModel());

        shader.SetUniform4f("u_Color", color);
        part->GetMesh().Draw();

        // Uses the same u_MVP, so the wireframe stays on its part
        if (wireframe)
        {
            shader.SetUniform4f("u_Color", wireframeColor);
            part->GetMesh().DrawWireframe();
        }
    }
}
