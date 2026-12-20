extends Node2D

const CELL := 48.0
const ORIGIN := Vector2(60, 90)
const SQRT3 := 1.7320508

var game := TdGame.new()
var level: Dictionary
var info: Dictionary
var snap: Dictionary
var selected := 0
var last_message := ""

func _ready() -> void:
	level = JSON.parse_string(FileAccess.get_file_as_string("res://level.json"))
	if typeof(level) != TYPE_DICTIONARY:
		last_message = "level.json: not found or not JSON"
		return
	_start()

func _start() -> void:
	var problems: Array = game.load_level(level)
	if not problems.is_empty():
		last_message = "Level refused:\n" + "\n".join(problems)
		return
	info = game.get_info()
	snap = game.get_snapshot()
	last_message = ""

func _process(delta: float) -> void:
	if info.is_empty():
		return
	game.update(delta)
	snap = game.get_snapshot()
	if not snap["messages"].is_empty():
		last_message = snap["messages"][0]
	queue_redraw()

func _unhandled_input(event: InputEvent) -> void:
	if info.is_empty():
		return
	if event is InputEventKey and event.pressed:
		if event.keycode == KEY_R:
			_start()
		elif event.keycode >= KEY_1 and event.keycode <= KEY_9:
			selected = mini(event.keycode - KEY_1, info["structure_defs"].size() - 1)
	elif event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		var cell = _cell_at(event.position)
		if cell != null:
			var problem: String = game.build(info["structure_defs"][selected]["id"], cell.x, cell.y)
			if problem != "":
				last_message = problem

func _to_screen(x: float, y: float) -> Vector2:
	return ORIGIN + Vector2(x, y) * CELL

func _cell_center(c: Vector2i) -> Vector2:
	return _to_screen(c.x + c.y / 2.0, c.y * SQRT3 / 2.0)

func _cell_at(point: Vector2):
	for c in info["map_cells"]:
		if _cell_center(c).distance_to(point) <= CELL * 0.5:
			return c
	return null

func _hex(center: Vector2, color: Color) -> void:
	var points := PackedVector2Array()
	for i in 6:
		points.append(center + Vector2.from_angle(deg_to_rad(30 + 60 * i)) * (CELL / SQRT3 - 1))
	draw_colored_polygon(points, color)

func _draw() -> void:
	var font := ThemeDB.fallback_font
	if info.is_empty():
		draw_string(font, Vector2(20, 40), last_message, HORIZONTAL_ALIGNMENT_LEFT, -1, 18)
		return

	for c in info["map_cells"]:
		_hex(_cell_center(c), Color(0.25, 0.32, 0.25))
	for c in info["road"]:
		_hex(_cell_center(c), Color(0.55, 0.45, 0.3))
	for s in snap["structures"]:
		_hex(_to_screen(s["x"], s["y"]), Color(0.2, 0.4, 0.9))
	for e in snap["enemies"]:
		var p := _to_screen(e["x"], e["y"])
		draw_circle(p, 9, Color(0.85, 0.2, 0.2))
		draw_rect(Rect2(p + Vector2(-12, -18), Vector2(24.0 * e["health"] / e["max_health"], 4)), Color.GREEN)

	var def: Dictionary = info["structure_defs"][selected]
	var hud := "Coins: %d   Lives: %d   Tower [%d]: %s (%d coins)" % [snap["coins"], snap["lives"], selected + 1, def["id"], def["cost"]]
	draw_string(font, Vector2(20, 30), hud, HORIZONTAL_ALIGNMENT_LEFT, -1, 18)
	draw_string(font, Vector2(20, 56), last_message, HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color(1, 0.8, 0.3))
	if snap["outcome"] != "running":
		var text := "VICTORY" if snap["outcome"] == "won" else "DEFEAT"
		draw_string(font, Vector2(320, 300), text + "  (R: again)", HORIZONTAL_ALIGNMENT_LEFT, -1, 36)
