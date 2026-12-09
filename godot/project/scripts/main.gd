func _ready() -> void:
	var text := _run()
	print(text)
	var label := Label.new()
	label.text = text
	label.position = Vector2(20, 20)
	add_child(label)


func _run() -> String:
	var parsed = JSON.parse_string(FileAccess.get_file_as_string("res://level.json"))
	if typeof(parsed) != TYPE_DICTIONARY:
		return "level.json: not found or not JSON"

	var game := TdGame.new()
	var problems: Array = game.load_level(parsed)
	if not problems.is_empty():
		return "Level refused:\n" + "\n".join(problems)

	game.tick()
	var info: Dictionary = game.get_info()
	return "Core is running.\nLevel '%s': %d cells, road %d, %d structure type(s), %d enemy type(s), %d wave(s).\nTick: %d" % [
		info["name"], info["cells"], info["road_length"], info["structures"], info["enemies"], info["waves"],
		game.get_snapshot()["tick"]]
