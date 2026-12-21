extends CanvasLayer

const Sprites := preload("res://scripts/sprites.gd")

signal tower_chosen(index: int)

const SHOP_POSITION := Vector2(20, 620)
const BUTTON_SIZE := Vector2(230, 64)
const AFFORDABLE := Color.WHITE
const UNAFFORDABLE := Color(0.5, 0.5, 0.5)
const CHOSEN := Color(1.0, 0.95, 0.6)

var coins_label := Label.new()
var lives_label := Label.new()
var message_label := Label.new()
var shop := HBoxContainer.new()
var buttons: Array[Button] = []
var overlay := ColorRect.new()
var overlay_title := Label.new()
var overlay_hint := Label.new()

func _ready() -> void:
	var coin := Sprite2D.new()
	coin.texture = Sprites.texture("coin")
	coin.position = Vector2(36, 34)
	coin.scale = Vector2(2.5, 2.5)
	add_child(coin)
	_place_label(coins_label, Vector2(62, 14), 28)

	var heart := Polygon2D.new()
	heart.polygon = _heart_points(0.9)
	heart.color = Color(0.9, 0.2, 0.3)
	heart.position = Vector2(200, 34)
	add_child(heart)
	_place_label(lives_label, Vector2(226, 14), 28)

	_place_label(message_label, Vector2(20, 64), 20)
	message_label.modulate = Color(1, 0.8, 0.3)

	var shelf := ScrollContainer.new()
	shelf.position = SHOP_POSITION
	shelf.size = Vector2(1240, 94)
	shelf.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	add_child(shelf)
	shop.add_theme_constant_override("separation", 10)
	shelf.add_child(shop)

	_build_overlay()

func show_message(text: String) -> void:
	message_label.text = text

func show_state(snap: Dictionary, info: Dictionary, selected: int) -> void:
	var defs: Array = info["structure_defs"]
	if buttons.size() != defs.size():
		_build_shop(defs)
	coins_label.text = str(snap["coins"])
	lives_label.text = str(snap["lives"])
	for i in buttons.size():
		buttons[i].set_pressed_no_signal(i == selected)
		if snap["coins"] < defs[i]["cost"]:
			buttons[i].modulate = UNAFFORDABLE
		else:
			buttons[i].modulate = CHOSEN if i == selected else AFFORDABLE
	overlay.visible = snap["outcome"] != "running"
	overlay_title.text = "ПОБЕДА" if snap["outcome"] == "won" else "ПОРАЖЕНИЕ"

func _place_label(label: Label, at: Vector2, size: int) -> void:
	label.position = at
	label.add_theme_font_size_override("font_size", size)
	add_child(label)

func _heart_points(factor: float) -> PackedVector2Array:
	var points := PackedVector2Array()
	for i in 40:
		var t := TAU * i / 40
		var x := 16 * pow(sin(t), 3)
		var y := 13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t)
		points.append(Vector2(x, -y) * factor)
	return points

func _build_shop(defs: Array) -> void:
	for button in buttons:
		button.queue_free()
	buttons.clear()
	for i in defs.size():
		var button := Button.new()
		button.toggle_mode = true
		button.focus_mode = Control.FOCUS_NONE
		button.custom_minimum_size = BUTTON_SIZE
		button.text = "%d. %s  —  %d" % [i + 1, defs[i]["id"], defs[i]["cost"]]
		var picture := Sprites.own("body", defs[i]["id"])
		if picture != null:
			button.icon = picture
		elif defs[i]["kind"] == "tower":
			button.icon = Sprites.texture("gun", defs[i]["id"])
		button.expand_icon = true
		button.add_theme_constant_override("icon_max_width", 44)
		button.pressed.connect(tower_chosen.emit.bind(i))
		shop.add_child(button)
		buttons.append(button)

func _build_overlay() -> void:
	overlay.set_anchors_preset(Control.PRESET_FULL_RECT)
	overlay.color = Color(0, 0, 0, 0.6)
	overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay.visible = false
	add_child(overlay)
	var column := VBoxContainer.new()
	column.set_anchors_preset(Control.PRESET_FULL_RECT)
	column.alignment = BoxContainer.ALIGNMENT_CENTER
	column.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay.add_child(column)
	overlay_title.add_theme_font_size_override("font_size", 80)
	overlay_hint.text = "R — заново"
	overlay_hint.add_theme_font_size_override("font_size", 32)
	for label in [overlay_title, overlay_hint]:
		label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		column.add_child(label)
