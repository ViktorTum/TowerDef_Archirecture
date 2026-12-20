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

func sync(snap: Dictionary) -> void:
	_sync_entries(tower_entries, snap["structures"], _make_tower)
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
	for container in [towers, enemies, projectiles, effects]:
		for child in container.get_children():
			child.queue_free()
	tower_entries.clear()
	enemy_entries.clear()
	projectile_entries.clear()
	enemy_points.clear()

func _process(delta: float) -> void:
	var weight := 1.0 - exp(-FOLLOW_SPEED * delta)
	for entries in [tower_entries, enemy_entries, projectile_entries]:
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
		entries[id]["angle"] = v["angle"] + PI / 2
	var gone := []
	for id in entries.keys():
		if not seen.has(id):
			gone.append(entries[id])
			entries.erase(id)
	return gone

func _entry(node: Node2D, turn: Node2D, v: Dictionary) -> Dictionary:
	var pos := Board.to_screen(v["x"], v["y"])
	var angle: float = v["angle"] + PI / 2
	node.position = pos
	turn.rotation = angle
	return {"node": node, "turn": turn, "from": pos, "pos": pos, "angle": angle}

func _make_sprite(texture: Texture2D, factor := 1.0) -> Sprite2D:
	var sprite := Sprite2D.new()
	sprite.texture = texture
	sprite.scale = Vector2(factor, factor)
	return sprite

func _make_tower(v: Dictionary) -> Dictionary:
	var node := Node2D.new()
	node.add_child(_make_sprite(Sprites.texture("base", v["type"]), TOWER_SCALE))
	var gun := _make_sprite(Sprites.texture("gun", v["type"]), TOWER_SCALE)
	node.add_child(gun)
	towers.add_child(node)
	return _entry(node, gun, v)

func _make_enemy(v: Dictionary) -> Dictionary:
	var node := Node2D.new()
	var body := _make_sprite(Sprites.texture("enemy", v["type"]), ENEMY_SCALE)
	node.add_child(body)
	var back := ColorRect.new()
	back.color = Color(0, 0, 0, 0.6)
	back.position = BAR_OFFSET
	back.size = BAR_SIZE
	node.add_child(back)
	var fill := ColorRect.new()
	fill.color = Color(0.3, 0.9, 0.3)
	fill.size = BAR_SIZE
	back.add_child(fill)
	enemies.add_child(node)
	var entry := _entry(node, body, v)
	entry["fill"] = fill
	return entry

func _make_projectile(v: Dictionary) -> Dictionary:
	var sprite := _make_sprite(Sprites.texture("bullet", v["type"]), PROJECTILE_SCALE)
	projectiles.add_child(sprite)
	return _entry(sprite, sprite, v)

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
	_spawn_effect("hit" if landed else "miss", start)
	entry["node"].queue_free()

func _spawn_effect(kind: String, at: Vector2) -> void:
	var sprite := _make_sprite(Sprites.texture(kind), 0.7)
	sprite.position = at
	effects.add_child(sprite)
	var tween := create_tween().set_parallel()
	tween.tween_property(sprite, "modulate:a", 0.0, EFFECT_TIME)
	tween.tween_property(sprite, "scale", Vector2(1.2, 1.2), EFFECT_TIME)
	tween.chain().tween_callback(sprite.queue_free)
