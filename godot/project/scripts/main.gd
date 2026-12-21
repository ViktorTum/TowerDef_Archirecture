extends Node2D

const Board := preload("res://scripts/board.gd")

@onready var board: Node2D = $Board
@onready var entities: Node2D = $Entities
@onready var hud: CanvasLayer = $Hud

var game := TdGame.new()
var level: Dictionary
var info: Dictionary
var snap: Dictionary
var selected := 0
var last_message := ""

func _ready() -> void:
	hud.tower_chosen.connect(_choose)
	var parsed = JSON.parse_string(FileAccess.get_file_as_string("res://level.json"))
	if typeof(parsed) != TYPE_DICTIONARY:
		_say("level.json: not found or not JSON")
		return
	level = parsed
	_start()

func _start() -> void:
	var problems: Array = game.load_level(level)
	if not problems.is_empty():
		_say("Level refused:\n" + "\n".join(problems))
		return
	preload("res://scripts/sprites.gd").configure(level)
	info = game.get_info()
	snap = game.get_snapshot()
	var bounds := Rect2(Board.cell_center(info["map_cells"][0]), Vector2.ZERO)
	for cell in info["map_cells"]:
		bounds = bounds.expand(Board.cell_center(cell))
	bounds = bounds.grow(Board.HEX_RADIUS + 12.0)
	var area := Rect2(24, 92, 1232, 510)
	var factor := minf(1.0, minf(area.size.x / bounds.size.x, area.size.y / bounds.size.y))
	scale = Vector2.ONE * factor
	position = area.get_center() - bounds.get_center() * factor
	board.setup(info)
	entities.clear()
	entities.setup(info)
	_say("")

func _say(text: String) -> void:
	last_message = text
	hud.show_message(text)

func _choose(index: int) -> void:
	selected = mini(index, info["structure_defs"].size() - 1)

func _process(delta: float) -> void:
	if info.is_empty():
		return
	game.update(delta)
	snap = game.get_snapshot()
	if not snap["messages"].is_empty():
		_say(snap["messages"][0])
	entities.sync(snap)
	board.show_state(snap, info["structure_defs"][selected])
	hud.show_state(snap, info, selected)

func _unhandled_input(event: InputEvent) -> void:
	if info.is_empty():
		return
	if event is InputEventKey and event.pressed:
		if event.keycode == KEY_R:
			_start()
		elif event.keycode >= KEY_1 and event.keycode <= KEY_9:
			_choose(event.keycode - KEY_1)
	elif event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		var cell = board.cell_at(board.get_local_mouse_position())
		if cell != null:
			var problem: String = game.build(info["structure_defs"][selected]["id"], cell.x, cell.y)
			if problem != "":
				_say(problem)
