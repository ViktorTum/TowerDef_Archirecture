extends Node2D

const Board := preload("res://scripts/board.gd")
const Sprites := preload("res://scripts/sprites.gd")

const FOLLOW_SPEED := 20.0
const HIT_RADIUS := 0.3
const MISS_DISTANCE := HIT_RADIUS * Board.CELL * 1.3
const TOWER_SCALE := 0.8
const ENEMY_SCALE := 1.6
const PROJECTILE_SCALE := 1.4
const BAR_SIZE := Vector2(30, 4)
const BAR_OFFSET := Vector2(-15, -34)
const EFFECT_TIME := 0.3

@onready var towers: Node2D = $Towers
@onready var enemies: Node2D = $Enemies
@onready var projectiles: Node2D = $Projectiles
@onready var effects: Node2D = $Effects

var tower_entries := {}
var enemy_entries := {}
var projectile_entries := {}
var enemy_points: Array[Vector2] = []
var unit_entries := {}
var units: Node2D
var defs := {}

func _ready() -> void:
	units = Node2D.new()
	add_child(units)
	move_child(units, enemies.get_index() + 1)

func setup(info: Dictionary) -> void:
	defs.clear()
	for def in info["structure_defs"]:
		defs[def["id"]] = def

func sync(snap: Dictionary) -> void:
	for entry in _sync_entries(tower_entries, snap["structures"], _make_tower):
		entry["node"].queue_free()
	for v in snap["structures"]:
		_update_bar(tower_entries[v["id"]], v)
	for entry in _sync_entries(unit_entries, snap["units"], _make_unit):
		entry["node"].queue_free()
	for v in snap["units"]:
		_update_bar(unit_entries[v["id"]], v)
	var gone_enemies := _sync_entries(enemy_entries, snap["enemies"], _make_enemy)
	for e in snap["enemies"]:
		var entry: Dictionary = enemy_entries[e["id"]]
		entry["fill"].size.x = BAR_SIZE.x * e["health"] / e["max_health"]
		entry["turn"].modulate.a = 0.5 if e["dodging"] else 1.0
	for entry in gone_enemies:
		entry["node"].queue_free()
	var gone_projectiles := _sync_entries(projectile_entries, snap["projectiles"], _make_projectile)
	var current_points: Array[Vector2] = []
	for e in snap["enemies"]:
		current_points.append(Board.to_screen(e["x"], e["y"]))
	for entry in gone_projectiles:
		_finish_projectile(entry, enemy_points + current_points)
	enemy_points = current_points

func clear() -> void:
	for container in [towers, enemies, projectiles, effects, units]:
		for child in container.get_children():
			child.queue_free()
	tower_entries.clear()
	enemy_entries.clear()
	unit_entries.clear()
	projectile_entries.clear()
	enemy_points.clear()

func _process(delta: float) -> void:
	var weight := 1.0 - exp(-FOLLOW_SPEED * delta)
	for entries in [tower_entries, enemy_entries, projectile_entries, unit_entries]:
		for entry in entries.values():
			var node: Node2D = entry["node"]
			var turn: Node2D = entry["turn"]
			node.position = node.position.lerp(entry["pos"], weight)
			turn.rotation = lerp_angle(turn.rotation, entry["angle"], weight)

func _sync_entries(entries: Dictionary, views: Array, make: Callable) -> Array:
	var seen := {}
	for v in views:
		var id: int = v["id"]
		seen[id] = true
		if not entries.has(id):
			entries[id] = make.call(v)
		entries[id]["from"] = entries[id]["pos"]
		entries[id]["pos"] = Board.to_screen(v["x"], v["y"])
		entries[id]["angle"] = v.get("angle", -PI / 2) + PI / 2
	var gone := []
	for id in entries.keys():
		if not seen.has(id):
			gone.append(entries[id])
			entries.erase(id)
	return gone

func _entry(node: Node2D, turn: Node2D, v: Dictionary) -> Dictionary:
	var pos := Board.to_screen(v["x"], v["y"])
	var angle: float = v.get("angle", -PI / 2) + PI / 2
	node.position = pos
	turn.rotation = angle
	return {"node": node, "turn": turn, "from": pos, "pos": pos, "angle": angle}

func _make_sprite(texture: Texture2D, factor := 1.0) -> Sprite2D:
	var sprite := Sprite2D.new()
	sprite.texture = texture
	sprite.scale = Vector2(factor, factor)
	return sprite

func _add_bar(node: Node2D, entry: Dictionary, at: Vector2) -> void:
	var back := ColorRect.new()
	back.color = Color(0, 0, 0, 0.6)
	back.position = at
	back.size = BAR_SIZE
	node.add_child(back)
	var fill := ColorRect.new()
	fill.color = Color(0.3, 0.9, 0.3)
	fill.size = BAR_SIZE
	back.add_child(fill)
	entry["fill"] = fill

func _update_bar(entry: Dictionary, v: Dictionary) -> void:
	if entry.has("fill") and v["max_health"] > 0:
		entry["fill"].size.x = BAR_SIZE.x * clampf(v["health"] / v["max_health"], 0.0, 1.0)

func _shape(points: Array, color: Color) -> Polygon2D:
	var shape := Polygon2D.new()
	shape.polygon = PackedVector2Array(points)
	shape.color = color
	return shape

func _make_tower(v: Dictionary) -> Dictionary:
	var node := Node2D.new()
	var kind: String = defs[v["type"]]["kind"]
	var picture := Sprites.own("body", v["type"])
	var turn := Node2D.new()
	node.add_child(turn)
	if picture != null:
		node.add_child(_make_sprite(picture))
	elif kind == "barricade":
		for x in [-18, -4, 10]:
			node.add_child(_shape([Vector2(x, -18), Vector2(x + 8, -18), Vector2(x + 8, 18), Vector2(x, 18)], Color(0.45, 0.26, 0.12)))
		node.add_child(_shape([Vector2(-22, -5), Vector2(22, -5), Vector2(22, 3), Vector2(-22, 3)], Color(0.62, 0.4, 0.2)))
	elif kind == "spawner":
		node.add_child(_shape([Vector2(-18, -2), Vector2(0, -20), Vector2(18, -2)], Color(0.7, 0.25, 0.2)))
		node.add_child(_shape([Vector2(-14, -2), Vector2(14, -2), Vector2(14, 18), Vector2(-14, 18)], Color(0.85, 0.75, 0.55)))
		node.add_child(_shape([Vector2(-4, 6), Vector2(4, 6), Vector2(4, 18), Vector2(-4, 18)], Color(0.35, 0.22, 0.12)))
	else:
		node.add_child(_make_sprite(Sprites.texture("base", v["type"]), TOWER_SCALE))
		turn.add_child(_make_sprite(Sprites.texture("gun", v["type"]), TOWER_SCALE))
		node.move_child(turn, -1)
	towers.add_child(node)
	var entry := _entry(node, turn, v)
	if v["max_health"] > 0:
		_add_bar(node, entry, Vector2(-15, 20))
	return entry

func _make_unit(v: Dictionary) -> Dictionary:
	var node := Node2D.new()
	var picture := Sprites.own("unit", v["type"])
	if picture != null:
		node.add_child(_make_sprite(picture))
	else:
		var dot := []
		for i in 16:
			dot.append(Vector2.from_angle(TAU * i / 16) * 9.0)
		node.add_child(_shape(dot, Color(0.2, 0.45, 0.95)))
		node.add_child(_shape([Vector2(-3, -3), Vector2(3, -3), Vector2(3, 3), Vector2(-3, 3)], Color.WHITE))
	units.add_child(node)
	var entry := _entry(node, Node2D.new(), v)
	node.add_child(entry["turn"])
	_add_bar(node, entry, Vector2(-15, -20))
	return entry

func _make_enemy(v: Dictionary) -> Dictionary:
	var node := Node2D.new()
	var picture := Sprites.own("enemy", v["type"])
	var turn: Node2D
	if picture != null:
		turn = Node2D.new()
		turn.add_child(_make_sprite(picture))
	else:
		turn = _make_sprite(Sprites.texture("enemy", v["type"]), ENEMY_SCALE)
	node.add_child(turn)
	enemies.add_child(node)
	var entry := _entry(node, turn, v)
	_add_bar(node, entry, BAR_OFFSET)
	return entry

func _make_projectile(v: Dictionary) -> Dictionary:
	var picture := Sprites.own("projectile", v["type"])
	var sprite := _make_sprite(picture) if picture != null else _make_sprite(Sprites.texture("bullet", v["type"]), PROJECTILE_SCALE)
	projectiles.add_child(sprite)
	var entry := _entry(sprite, sprite, v)
	entry["type"] = v["type"]
	return entry

func _finish_projectile(entry: Dictionary, targets: Array) -> void:
	var start: Vector2 = entry["pos"]
	var from: Vector2 = entry["from"]
	var finish := start + (start - from)
	var landed := false
	for point in targets:
		var nearest := Geometry2D.get_closest_point_to_segment(point, start, finish)
		if nearest.distance_to(point) <= MISS_DISTANCE:
			landed = true
			break
	_spawn_effect("hit" if landed else "miss", start, entry["type"])
	if landed and defs[entry["type"]]["splash_radius"] > 0:
		_spawn_ring(start, defs[entry["type"]]["splash_radius"] * Board.CELL)
	entry["node"].queue_free()

func _spawn_effect(kind: String, at: Vector2, type: String) -> void:
	var picture: Texture2D = Sprites.own("impact", type) if kind == "hit" else null
	var sprite := _make_sprite(picture) if picture != null else _make_sprite(Sprites.texture(kind), 0.7)
	sprite.position = at
	effects.add_child(sprite)
	_fade(sprite, sprite.scale * 1.7)

func _spawn_ring(at: Vector2, radius: float) -> void:
	var ring := Line2D.new()
	for i in 33:
		ring.add_point(Vector2.from_angle(TAU * i / 32) * radius)
	ring.width = 3.0
	ring.default_color = Color(1.0, 0.6, 0.2, 0.9)
	ring.position = at
	ring.scale = Vector2(0.4, 0.4)
	effects.add_child(ring)
	_fade(ring, Vector2.ONE)

func _fade(node: Node2D, grown: Vector2) -> void:
	var tween := create_tween().set_parallel()
	tween.tween_property(node, "modulate:a", 0.0, EFFECT_TIME)
	tween.tween_property(node, "scale", grown, EFFECT_TIME)
	tween.chain().tween_callback(node.queue_free)
