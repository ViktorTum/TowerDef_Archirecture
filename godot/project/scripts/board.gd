extends Node2D

const Sprites := preload("res://scripts/sprites.gd")

const CELL := 64.0
const ORIGIN := Vector2(370, 222)
const SQRT3 := 1.7320508
const HEX_RADIUS := CELL / SQRT3
const OK_COLOR := Color(0.25, 0.9, 0.35)
const DENIED_COLOR := Color(0.95, 0.25, 0.25)

var cells: Array
var road := {}
var taken := {}
var coins := 0
var selected_def: Dictionary
var path: Array

static func to_screen(x: float, y: float) -> Vector2:
	return ORIGIN + Vector2(x, y) * CELL

static func cell_center(c: Vector2i) -> Vector2:
	return to_screen(c.x + c.y / 2.0, c.y * SQRT3 / 2.0)

func _ready() -> void:
	texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED

func setup(info: Dictionary) -> void:
	cells = info["map_cells"]
	road.clear()
	for c in info["road"]:
		road[c] = true
	taken.clear()
	path = info["road"]
	queue_redraw()

func show_state(snap: Dictionary, def: Dictionary) -> void:
	taken.clear()
	for s in snap["structures"]:
		taken[Vector2i(s["q"], s["r"])] = true
	coins = snap["coins"]
	selected_def = def
	queue_redraw()

func cell_at(point: Vector2):
	for c in cells:
		if cell_center(c).distance_to(point) <= CELL * 0.5:
			return c
	return null

func _hex_points(center: Vector2) -> PackedVector2Array:
	var points := PackedVector2Array()
	for i in 6:
		points.append(center + Vector2.from_angle(deg_to_rad(30 + 60 * i)) * HEX_RADIUS)
	return points

func _outline(points: PackedVector2Array, color: Color, width: float) -> void:
	var closed := points.duplicate()
	closed.append(points[0])
	draw_polyline(closed, color, width)

func _next_to_path(cell: Vector2i) -> bool:
	for i in range(1, path.size() - 1):
		if cell_center(cell).distance_to(cell_center(path[i])) < CELL * 1.1:
			return true
	return false

func _fits(cell: Vector2i, kind: String) -> bool:
	var inner: bool = road.has(cell) and cell != path[0] and cell != path[-1]
	if kind == "barricade":
		return inner
	if kind == "spawner":
		return inner or (not road.has(cell) and _next_to_path(cell))
	return not road.has(cell)

func _draw() -> void:
	var grass := Sprites.texture("grass")
	var dirt := Sprites.texture("road")
	for c in cells:
		var texture := dirt if road.has(c) else grass
		var points := _hex_points(cell_center(c))
		var uvs := PackedVector2Array()
		for p in points:
			uvs.append(p / texture.get_size())
		draw_colored_polygon(points, Color.WHITE, uvs, texture)
		_outline(points, Color(0, 0, 0, 0.3), 1.0)
		var extra := Sprites.own("road" if road.has(c) else "grass")
		if extra != null:
			draw_texture(extra, cell_center(c) - extra.get_size() / 2.0)

	var hover = cell_at(get_local_mouse_position())
	if hover == null or selected_def.is_empty():
		return
	var can_build: bool = _fits(hover, selected_def["kind"]) and not taken.has(hover) and coins >= selected_def["cost"]
	var color := OK_COLOR if can_build else DENIED_COLOR
	var center := cell_center(hover)
	var radius: float = selected_def["range"] * CELL
	if radius > 0:
		draw_circle(center, radius, Color(color, 0.12))
		draw_arc(center, radius, 0, TAU, 64, Color(color, 0.7), 2.0)
	_outline(_hex_points(center), color, 3.0)
