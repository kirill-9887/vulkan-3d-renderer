#include "scene_example.hpp"

Scene example_scene::get_example() {
    Scene scene;

    scene.camera.position = glm::vec3(0.0f, -2.05f, -2.4f);

    auto &material_1 = scene.materials.emplace_back(Material());
    material_1.name = "Texture material 1";
    material_1.texture_idx = 7;
    material_1.specular_texture_idx = 0;
    const uint32_t material_1_id = static_cast<uint32_t>(scene.materials.size() - 1);

    auto &material_2 = scene.materials.emplace_back(Material());
    material_2.name = "Texture material 2";
    material_2.texture_idx = 4;
    const uint32_t material_2_id = static_cast<uint32_t>(scene.materials.size() - 1);

    auto &specular_material = scene.materials.emplace_back(Material());
    specular_material.name = "Specular texture material";
    specular_material.albedo = glm::vec4(15.0f / 255.0f, 15.0f / 255.0f, 15.0f / 255.0f, 0.0f);
    specular_material.specular_color.w = 96.3f;
    specular_material.texture_idx = 2;
    specular_material.specular_texture_idx = 6;
    const uint32_t specular_material_id = static_cast<uint32_t>(scene.materials.size() - 1);

    auto &emissive_material = scene.materials.emplace_back(Material());
    emissive_material.name = "Emissive texture material";
    emissive_material.texture_idx = 8;
    emissive_material.emissive_texture_idx = 9;
    const uint32_t emissive_material_id = static_cast<uint32_t>(scene.materials.size() - 1);

    scene.meshes.emplace_back(DodecahedronMesh());
    const uint32_t dodecahedron_mesh_id = static_cast<uint32_t>(scene.meshes.size() - 1);

    Entity obj1{};
    obj1.name = "Texture demo";
    obj1.position = glm::vec3(0.0f, -2.0f, -5.0f);
    obj1.mesh_id = dodecahedron_mesh_id;
    obj1.material_id = material_1_id;
    obj1.animator.animation_enable = true;
    scene.objects.push_back(obj1);

    Entity obj2;
    obj2.name = "Non-trivial sampling demo";
    obj2.position = glm::vec3(7.0f, -2.0f, -5.0f);
    obj2.mesh_id = dodecahedron_mesh_id;
    obj2.material_id = material_2_id;
    obj2.animator.animation_enable = true;
    scene.objects.push_back(obj2);
    scene.non_trivial_sampling_obj_id = static_cast<uint32_t>(scene.objects.size() - 1);

    scene.non_trivial_sampling_enable = true;

    Entity obj3{};
    obj3.name = "Specular texture demo";
    obj3.position = glm::vec3(14.0f, -2.0f, -5.0f);
    obj3.mesh_id = dodecahedron_mesh_id;
    obj3.material_id = specular_material_id;
    obj3.animator.animation_enable = true;
    scene.objects.push_back(obj3);

    Entity obj4{};
    obj4.name = "Emissive texture demo";
    obj4.position = glm::vec3(21.0f, -2.0f, -5.0f);
    obj4.mesh_id = dodecahedron_mesh_id;
    obj4.material_id = emissive_material_id;
    obj4.animator.animation_enable = true;
    scene.objects.push_back(obj4);

    auto &floor_material = scene.materials.emplace_back(Material());
    floor_material.name = "Floor Material";
    floor_material.texture_idx = 5;
    floor_material.texture_scale = 20.0f;
    uint32_t floor_material_id = static_cast<uint32_t>(scene.materials.size() - 1);

    scene.meshes.emplace_back(PlaneMesh());
    const uint32_t plane_mesh_id = static_cast<uint32_t>(scene.meshes.size() - 1);

    Entity floor{};
    floor.name = "Floor";
    floor.position = glm::vec3(5.0f, -0.8f, -2.55f);
    floor.scale_factor = 2;
    floor.mesh_id = plane_mesh_id;
    floor.material_id = floor_material_id;
    scene.objects.push_back(floor);

    // PointLight light1;
    // light1.position = glm::vec3(-2.0f, -0.5f, -5.0f);
    // light1.color_and_intensity = glm::vec4(1.0f, 0.0f, 0.0f, 10.0f);
    // scene.point_lights.push_back(light1);

    // PointLight light2;
    // light2.position = glm::vec3(0.0f, -0.5f, -5.0f);
    // light2.color_and_intensity = glm::vec4(0.0f, 1.0f, 0.0f, 10.0f);
    // scene.point_lights.push_back(light2);

    // PointLight light3;
    // light3.position = glm::vec3(2.0f, -0.5f, -5.0f);
    // light3.color_and_intensity = glm::vec4(0.0f, 0.0f, 1.0f, 10.0f);
    // scene.point_lights.push_back(light3);

    return scene;
}