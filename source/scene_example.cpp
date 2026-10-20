#include "scene_example.hpp"

Scene example_scene::get_example() {
    Scene scene;

    scene.camera.position = glm::vec3(0.0f, -2.8f, 2.35f);
    scene.camera.rotation.x = -0.35f;

	auto& material_1 = scene.materials.emplace_back(Material());
	material_1.name = "Material 1";
    uint32_t material_1_id = static_cast<uint32_t>(scene.materials.size() - 1);

    auto& material_2 = scene.materials.emplace_back(Material());
	material_2.name = "Material 2";
    uint32_t material_2_id = static_cast<uint32_t>(scene.materials.size() - 1);

    auto& material_3 = scene.materials.emplace_back(Material());
	material_3.name = "Material 3";
    uint32_t material_3_id = static_cast<uint32_t>(scene.materials.size() - 1);

	scene.meshes.emplace_back(DodecahedronMesh());
	const uint32_t dodecahedron_mesh_id = static_cast<uint32_t>(scene.meshes.size() - 1);

	Entity obj1{};
	obj1.name         = "Regular dodecahedron 1";
	obj1.position     = glm::vec3(-2.0f, -2.0f, -5.0f);
	obj1.mesh_id      = dodecahedron_mesh_id;
	obj1.material_id  = material_1_id;
	scene.objects.push_back(obj1);
    
	Entity obj2;
    obj2.name         = "Regular dodecahedron 2";
	obj2.position     = glm::vec3(0.0f, -2.0f, -5.0f);
	obj2.mesh_id      = dodecahedron_mesh_id;
	obj2.material_id  = material_2_id;
	scene.objects.push_back(obj2);
    
	Entity obj3{};
    obj3.name         = "Regular dodecahedron 3";
	obj3.position     = glm::vec3(2.0f, -2.0f, -5.0f);
	obj3.mesh_id      = dodecahedron_mesh_id;
	obj3.material_id  = material_3_id;
	scene.objects.push_back(obj3);

    auto& floor_material = scene.materials.emplace_back(Material());
	floor_material.name = "Floor Material";
    floor_material.albedo = glm::vec4(0.5, 0.5, 0.5, 1.0);
    uint32_t floor_material_id = static_cast<uint32_t>(scene.materials.size() - 1);

	scene.meshes.emplace_back(PlaneMesh());
	const uint32_t plane_mesh_id = static_cast<uint32_t>(scene.meshes.size() - 1);

    Entity floor{};
	floor.name         = "Floor";
	floor.position     = glm::vec3(0.0f, 1.0f, -5.0f);
    floor.scale_factor = 1.0f;
	floor.mesh_id      = plane_mesh_id;
	floor.material_id  = floor_material_id;
	scene.objects.push_back(floor);

	PointLight light1;
	light1.position = glm::vec3(-2.0f, -0.5f, -5.0f);
	light1.color_and_intensity = glm::vec4(1.0f, 0.0f, 0.0f, 10.0f);
	scene.point_lights.push_back(light1);

	PointLight light2;
	light2.position = glm::vec3(0.0f, -0.5f, -5.0f);
	light2.color_and_intensity = glm::vec4(0.0f, 1.0f, 0.0f, 10.0f);
	scene.point_lights.push_back(light2);

	PointLight light3;
	light3.position = glm::vec3(2.0f, -0.5f, -5.0f);
	light3.color_and_intensity = glm::vec4(0.0f, 0.0f, 1.0f, 10.0f);
	scene.point_lights.push_back(light3);

    return scene;
}