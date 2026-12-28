#include <AL.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <iostream>

///////////////
// Rig Table //
///////////////

// Our choice of rotation limits for the bonus (total degrees around X, Y, Z). The arms and the legs are given for the left side
static const JointLimits neckLimits     = { glm::vec3( -30.0f, -70.0f, -25.0f), glm::vec3( 30.0f, 70.0f,  25.0f) };
static const JointLimits shoulderLimits = { glm::vec3( -90.0f, -30.0f, -20.0f), glm::vec3( 40.0f, 30.0f,  90.0f) };
static const JointLimits elbowLimits    = { glm::vec3(-100.0f, -30.0f, -10.0f), glm::vec3(  0.0f, 45.0f,  30.0f) };
static const JointLimits wristLimits    = { glm::vec3( -60.0f, -40.0f, -30.0f), glm::vec3( 60.0f, 40.0f,  30.0f) };
static const JointLimits hipLimits      = { glm::vec3( -60.0f, -20.0f,  -5.0f), glm::vec3( 40.0f, 20.0f,  35.0f) };
static const JointLimits kneeLimits     = { glm::vec3(   0.0f, -10.0f,  -5.0f), glm::vec3(110.0f, 10.0f,   5.0f) };

// The right side is a mirror image (x -> -x): rotations around X stay the same, and around Y and Z they are reversed
static JointLimits Mirror(const JointLimits& left)
{
    return { glm::vec3(left.min.x, -left.max.y, -left.max.z), glm::vec3(left.max.x, -left.min.y, -left.min.z) };
}

struct RigEntry
{
    std::string name;
    std::string parent;                    // Empty for the root
    bool movable = false;
    glm::vec3 pivot = glm::vec3(0.0f);     // Only for movable parts
    JointLimits limits = {};               // Only for movable parts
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
    { "face",      "coat",      true, glm::vec3( 0.00f,  1.00f, -0.10f), neckLimits },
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
    { "uparmL",    "coat",      true, glm::vec3( 1.28f,  0.50f, -0.36f), shoulderLimits },
    { "uparmR",    "coat",      true, glm::vec3(-1.28f,  0.50f, -0.36f), Mirror(shoulderLimits) },
    { "lowarmL",   "uparmL",    true, glm::vec3( 2.08f,  0.09f, -0.44f), elbowLimits },
    { "lowarmR",   "uparmR",    true, glm::vec3(-2.08f,  0.09f, -0.44f), Mirror(elbowLimits) },
    { "sleaveL",   "lowarmL" },
    { "sleaveR",   "lowarmR" },
    { "handL",     "lowarmL",   true, glm::vec3( 2.27f, -0.61f,  0.25f), wristLimits },
    { "handR",     "lowarmR",   true, glm::vec3(-2.27f, -0.61f,  0.25f), Mirror(wristLimits) },

    // Legs
    { "uplegL",    "pelvis",    true, glm::vec3( 0.42f, -1.25f, -0.05f), hipLimits },
    { "uplegR",    "pelvis",    true, glm::vec3(-0.42f, -1.25f, -0.05f), Mirror(hipLimits) },
    { "lowlegL",   "uplegL",    true, glm::vec3( 0.88f, -2.01f,  0.24f), kneeLimits },
    { "lowlegR",   "uplegR",    true, glm::vec3(-0.88f, -2.01f,  0.24f), Mirror(kneeLimits) },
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

BodyPart::BodyPart(std::unique_ptr<Mesh> mesh, BodyPart* parent, const glm::vec3& pivot, bool movable, const JointLimits& limits)
    : m_Mesh(std::move(mesh)), m_Parent(parent), m_Pivot(pivot), m_Movable(movable), m_Center(0.0f), m_Limits(limits)
{
    const std::vector<float>& vertices = m_Mesh->GetVertices();
    if (!vertices.empty())
    {
        glm::vec3 minCorner(vertices[0], vertices[1], vertices[2]);
        glm::vec3 maxCorner = minCorner;
        for (size_t i = 0; i < vertices.size(); i += Mesh::FloatsPerVertex)
        {
            glm::vec3 position(vertices[i], vertices[i + 1], vertices[i + 2]);
            minCorner = glm::min(minCorner, position);
            maxCorner = glm::max(maxCorner, position);
        }
        m_Center = (minCorner + maxCorner) / 2.0f;
    }
}

// Remove the float errors from the rotation of a rigid transformation (its translation doesn't change)
static glm::mat4 NormalizeRotation(const glm::mat4& matrix)
{
    glm::mat4 result = glm::mat4_cast(glm::normalize(glm::quat_cast(matrix)));
    result[3] = matrix[3];
    return result;
}

glm::mat4 BodyPart::GetParentFrame() const
{
    return m_Parent ? m_Parent->m_GlobalModel * m_Picking : m_Picking;
}

void BodyPart::ApplyPicking(const glm::mat4& worldTransform)
{
    // M_picking is placed after the parent's matrix, so the world transformation is expressed in the parent's coordinates
    glm::mat4 parentModel = m_Parent ? m_Parent->m_GlobalModel : glm::mat4(1.0f);
    m_Picking = NormalizeRotation(glm::inverse(parentModel) * worldTransform * parentModel * m_Picking);
}

bool BodyPart::IsWithinLimits(const glm::vec3& angles) const
{
    glm::vec3 total = m_KeyAngles + angles;
    for (int i = 0; i < 3; i++)
    {
        if ((angles[i] > 0.0f && total[i] > m_Limits.max[i]) || (angles[i] < 0.0f && total[i] < m_Limits.min[i]))
        {
            return false;
        }
    }
    return true;
}

glm::vec3 BodyPart::GetGlobalCenter() const
{
    return glm::vec3(m_GlobalModel * glm::vec4(m_Center, 1.0f));
}

void BodyPart::UpdateGlobalModel()
{
    // Read from right to left: move the pivot to the origin, rotate, move it back, then follow the picking and the parent
    glm::mat4 toPivot = glm::translate(glm::mat4(1.0f), m_Pivot);
    glm::mat4 fromPivot = glm::translate(glm::mat4(1.0f), -m_Pivot);
    m_GlobalModel = GetParentFrame() * toPivot * m_LocalRotation * fromPivot;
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

        m_Parts.push_back(std::make_unique<BodyPart>(std::move(partMesh), parent, entry.pivot, entry.movable, entry.limits));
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

bool AL::RotateJoint(BodyPart& joint, const glm::vec3& axis, float angleDegrees, bool worldAxes, bool limitsOn)
{
    // The angles are counted also when the limits are off, so they are right when the limits are turned on
    if (limitsOn && !joint.IsWithinLimits(axis * angleDegrees))
    {
        return false;
    }
    joint.AddKeyAngles(axis * angleDegrees);

    glm::mat4 step = glm::rotate(glm::mat4(1.0f), glm::radians(angleDegrees), axis);
    glm::mat4 rotation = joint.GetLocalRotation();

    if (worldAxes)
    {
        // Several keys can be handled between two frames, so make sure that the parent's matrix is up to date
        UpdateModelMatrices();

        // The rotation part of the parent's global matrix (its translation is dropped).
        // It includes the joint's own picking matrix, so it is right for a picked part as well
        glm::mat4 parentRotation = glm::mat4(glm::mat3(joint.GetParentFrame()));

        // Change of coordinate systems: express the world axis in the parent's coordinates.
        // The inverse of a rotation matrix is its transpose
        rotation = glm::transpose(parentRotation) * step * parentRotation * rotation;
    }
    else
    {
        rotation = rotation * step;
    }

    // Float errors add up over many steps, so normalize to keep it a pure rotation (without scale or shear)
    joint.SetLocalRotation(NormalizeRotation(rotation));
    return true;
}

void AL::ResetJoints()
{
    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        part->ResetJoint();
    }
}

void AL::TranslatePicked(BodyPart& part, const glm::vec3& translation)
{
    UpdateModelMatrices();
    part.ApplyPicking(glm::translate(glm::mat4(1.0f), translation));
}

void AL::RotatePicked(BodyPart& part, const glm::mat4& rotation)
{
    UpdateModelMatrices();

    // Like the joints, but around the current center of the part instead of its pivot
    glm::vec3 center = part.GetGlobalCenter();
    part.ApplyPicking(glm::translate(glm::mat4(1.0f), center) * rotation * glm::translate(glm::mat4(1.0f), -center));
}

void AL::ResetPicking()
{
    for (const std::unique_ptr<BodyPart>& part : m_Parts)
    {
        part->ResetPicking();
    }
}

// The ID of a part is its index + 1 in the red channel (0 is the black background), enough for 255 parts
void AL::DrawIDs(Shader& shader, const glm::mat4& viewProjection)
{
    UpdateModelMatrices();

    shader.SetUniform1i("u_PickingMode", 1);
    for (size_t i = 0; i < m_Parts.size(); i++)
    {
        glm::vec4 color = glm::vec4((float) (i + 1) / 255.0f, 0.0f, 0.0f, 1.0f);
        shader.SetUniform4f("u_Color", color);
        shader.SetUniformMat4f("u_MVP", viewProjection * m_Parts[i]->GetGlobalModel());

        // Not Mesh::Draw(): it pushes the triangles backward in the Depth Buffer (to make place for the wireframe),
        // and the picking needs their exact depth
        m_Parts[i]->GetMesh().Bind();
        GLCall(glDrawElements(GL_TRIANGLES, m_Parts[i]->GetMesh().GetCount(), GL_UNSIGNED_INT, nullptr));
    }
    shader.SetUniform1i("u_PickingMode", 0);
}

BodyPart* AL::FindPartByID(const unsigned char color[4]) const
{
    size_t id = color[0];
    return (id >= 1 && id <= m_Parts.size()) ? m_Parts[id - 1].get() : nullptr;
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
