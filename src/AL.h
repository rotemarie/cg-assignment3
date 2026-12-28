#pragma once

#include <glm/glm.hpp>

#include <Mesh.h>
#include <Shader.h>

#include <memory>
#include <string>
#include <vector>

// The minimum and maximum total angle (in degrees) of a joint around each of its axes
struct JointLimits
{
    glm::vec3 min = glm::vec3(0.0f);
    glm::vec3 max = glm::vec3(0.0f);
};

// One body part of AL: its mesh and its place in the hierarchy
class BodyPart
{
    private:
        std::unique_ptr<Mesh> m_Mesh;
        BodyPart* m_Parent;       // nullptr for the root (the pelvis)
        glm::vec3 m_Pivot;        // The joint, in AL's model space. Not used by rigid parts (their rotation stays the identity)
        bool m_Movable;           // true when the part has a joint in the Rig Table
        glm::vec3 m_Center;       // Center of the mesh's bounding box, in AL's model space

        JointLimits m_Limits;
        glm::vec3 m_KeyAngles = glm::vec3(0.0f);       // Total angle that the keys rotated the joint around X, Y, Z (degrees)

        glm::mat4 m_LocalRotation = glm::mat4(1.0f);   // Rotation of the joint, relative to the parent
        glm::mat4 m_Picking = glm::mat4(1.0f);         // Movement by the Color Picking mode (the identity when the part is in its place)
        glm::mat4 m_GlobalModel = glm::mat4(1.0f);     // Model matrix of the current frame
    public:
        BodyPart(std::unique_ptr<Mesh> mesh, BodyPart* parent, const glm::vec3& pivot, bool movable, const JointLimits& limits);

        // M_global(part) = M_global(parent) * M_picking * T(pivot) * R_local * T(-pivot)
        // The parent's Model matrix must be already updated
        void UpdateGlobalModel();

        // The matrix that the joint rotation is relative to: M_global(parent) * M_picking
        glm::mat4 GetParentFrame() const;

        // Move the part by a rigid transformation that is given in world space (added to its current picking matrix)
        void ApplyPicking(const glm::mat4& worldTransform);
        inline void ResetPicking() { m_Picking = glm::mat4(1.0f); }

        // Current center of the part, in world space
        glm::vec3 GetGlobalCenter() const;

        // Check if the joint can be rotated by these angles (X, Y, Z, in degrees) without passing its limits.
        // A joint that is already past a limit can only rotate back
        bool IsWithinLimits(const glm::vec3& angles) const;
        inline void AddKeyAngles(const glm::vec3& angles) { m_KeyAngles += angles; }

        // Return the joint to its initial rotation
        inline void ResetJoint() { m_LocalRotation = glm::mat4(1.0f); m_KeyAngles = glm::vec3(0.0f); }

        inline void SetLocalRotation(const glm::mat4& rotation) { m_LocalRotation = rotation; }

        inline const Mesh& GetMesh() const { return *m_Mesh; }
        inline const std::string& GetName() const { return m_Mesh->GetName(); }
        inline const BodyPart* GetParent() const { return m_Parent; }
        inline const glm::vec3& GetPivot() const { return m_Pivot; }
        inline bool IsMovable() const { return m_Movable; }
        inline const glm::mat4& GetLocalRotation() const { return m_LocalRotation; }
        inline const glm::mat4& GetGlobalModel() const { return m_GlobalModel; }
};

// All of AL's body parts, connected by the Rig Table of the assignment
class AL
{
    private:
        // Parents always appear before their children, so one pass over the list updates the whole hierarchy.
        // Held by pointers, so the parent pointers stay valid when the list grows
        std::vector<std::unique_ptr<BodyPart>> m_Parts;
    public:
        // Load the parts (.ply) from the folder and connect them
        AL(const std::string& meshesFolder);

        // Find a part by the name of its mesh, for example "handL" (nullptr when it doesn't exist)
        BodyPart* FindPart(const std::string& name) const;

        // Compute the Model matrices of all the parts, from the root down
        void UpdateModelMatrices();

        // Rotate a joint by a step around the X, Y or Z axis (unit vector). The step is added to its current rotation.
        // worldAxes = false: around the joint's current axes (after its own and its parents' rotations)
        // worldAxes = true: around the global axes, through the joint pivot
        // limitsOn = true: a rotation that passes the limits of the joint is ignored, and false is returned
        bool RotateJoint(BodyPart& joint, const glm::vec3& axis, float angleDegrees, bool worldAxes, bool limitsOn = false);

        // Cancel all the joint rotations
        void ResetJoints();

        // Color Picking: move or rotate a part (and its children) in world space. The rotation is around its current center
        void TranslatePicked(BodyPart& part, const glm::vec3& translation);
        void RotatePicked(BodyPart& part, const glm::mat4& rotation);

        // Return all the picked parts to their places
        void ResetPicking();

        // Draw every part with a unique flat color, for the Color Picking
        void DrawIDs(Shader& shader, const glm::mat4& viewProjection);

        // Convert a color that was drawn by DrawIDs to its part (nullptr for the black background)
        BodyPart* FindPartByID(const unsigned char color[4]) const;

        // Draw all the parts, each one with its own Model matrix (call UpdateModelMatrices() before)
        void Draw(Shader& shader, const glm::mat4& viewProjection, bool wireframe) const;

        inline const std::vector<std::unique_ptr<BodyPart>>& GetParts() const { return m_Parts; }
};
