#include "scene.hpp"

Scene::Scene() {
    auto& material = materials.emplace_back(Material());
	material.name = "Base Material";

	meshes.emplace_back(PointLight().getMarkerMesh());
	const uint32_t point_light_mesh_id{0};

	Entity point_light_marker{};
	point_light_marker.special_type = static_cast<uint32_t>(ObjectSpecialType::POINT_LIGHT_MARKER);
	point_light_marker.name         = "point_light_marker";
	point_light_marker.mesh_id      = point_light_mesh_id;
	point_light_marker.material_id  = BASE_MATERIAL_ID;
	objects.push_back(point_light_marker);

	meshes.emplace_back(SpotLight().getMarkerMesh());
	const uint32_t spot_light_mesh_id{1};

	Entity spot_light_inner_marker{};
	spot_light_inner_marker.special_type = static_cast<uint32_t>(ObjectSpecialType::SPOT_LIGHT_INNER_MARKER);
	spot_light_inner_marker.name         = "spot_light_inner_marker";
	spot_light_inner_marker.mesh_id      = spot_light_mesh_id;
	spot_light_inner_marker.material_id  = BASE_MATERIAL_ID;
	objects.push_back(spot_light_inner_marker);

	Entity spot_light_outer_marker{};
	spot_light_outer_marker.special_type = static_cast<uint32_t>(ObjectSpecialType::SPOT_LIGHT_OUTER_MARKER);
	spot_light_outer_marker.name         = "spot_light_outer_marker";
	spot_light_outer_marker.mesh_id      = spot_light_mesh_id;
	spot_light_outer_marker.material_id  = BASE_MATERIAL_ID;
	objects.push_back(spot_light_outer_marker);

	Entity spot_light_point_marker{};
	spot_light_point_marker.special_type = static_cast<uint32_t>(ObjectSpecialType::SPOT_LIGHT_POINT_MARKER);
	spot_light_point_marker.name         = "spot_light_point_marker";
	spot_light_point_marker.mesh_id      = point_light_mesh_id;
	spot_light_point_marker.material_id  = BASE_MATERIAL_ID;
	objects.push_back(spot_light_point_marker);
}

VertexesInfo Scene::get_vertexes_info() {
    VertexesInfo info{};
    for (auto& mesh : meshes) {
        const uint32_t vertices_offset = static_cast<uint32_t>(info.vertices.size());
        mesh.vertices_offset = vertices_offset;
        info.vertex_offsets.push_back(vertices_offset);

        info.vertices.insert(info.vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
        
        const uint32_t indices_offset = static_cast<uint32_t>(info.indices.size());
        mesh.indices_offset = indices_offset;
        info.index_offsets.push_back(indices_offset);
        
        info.indices.insert(info.indices.end(), mesh.indices.begin(), mesh.indices.end());
    }
    return info;
}