extends RefCounted

const FOLDER := "res://assets/kenney_td/"

static var cache := {}
static var custom := {}

const CUSTOM_SIZE := {"body": 52, "enemy": 40, "projectile": 18, "impact": 40, "unit": 28, "grass": 36, "road": 36}

static func texture(kind: String, type := "") -> Texture2D:
	var key := kind if type.is_empty() else "%s_%s" % [kind, type]
	if not cache.has(key):
		var path := FOLDER + key + ".png"
		if not ResourceLoader.exists(path):
			path = FOLDER + kind + "_default.png"
		cache[key] = load(path)
	return cache[key]

static func own(kind: String, type := "") -> Texture2D:
	return custom.get("%s_%s" % [kind, type])

static func _decode(data: Variant, size: int) -> Texture2D:
	if typeof(data) != TYPE_STRING or not data.begins_with("data:image/") or not data.contains(";base64,"):
		return null
	var bytes := Marshalls.base64_to_raw(data.get_slice(";base64,", 1))
	var image := Image.new()
	var result := ERR_FILE_UNRECOGNIZED
	if data.begins_with("data:image/png"):
		result = image.load_png_from_buffer(bytes)
	elif data.begins_with("data:image/jpeg"):
		result = image.load_jpg_from_buffer(bytes)
	elif data.begins_with("data:image/webp"):
		result = image.load_webp_from_buffer(bytes)
	if result != OK or image.is_empty():
		return null
	var factor := float(size) / maxi(image.get_width(), image.get_height())
	image.resize(maxi(1, roundi(image.get_width() * factor)), maxi(1, roundi(image.get_height() * factor)))
	return ImageTexture.create_from_image(image)

static func _keep(kind: String, type: String, data: Variant) -> void:
	var texture := _decode(data, CUSTOM_SIZE[kind])
	if texture != null:
		custom["%s_%s" % [kind, type]] = texture

static func _load_custom(level: Dictionary) -> void:
	custom.clear()
	var terrain = level.get("sprites")
	if typeof(terrain) == TYPE_DICTIONARY:
		for kind in ["grass", "road"]:
			_keep(kind, "", terrain.get(kind))
	for id in level["structures"]:
		var images = level["structures"][id].get("images")
		if typeof(images) == TYPE_DICTIONARY:
			for kind in ["body", "projectile", "impact", "unit"]:
				_keep(kind, id, images.get(kind))
	for id in level["enemies"]:
		_keep("enemy", id, level["enemies"][id].get("image"))

static func configure(level: Dictionary) -> void:
	cache.clear()
	_load_custom(level)
	for section in ["structures", "enemies"]:
		var kinds := ["enemy"] if section == "enemies" else ["base", "gun", "bullet"]
		for id in level[section]:
			var skin = level[section][id].get("sprite", id)
			if typeof(skin) != TYPE_STRING or not skin.is_valid_identifier():
				continue
			for kind in kinds:
				var path := FOLDER + "%s_%s.png" % [kind, skin]
				if ResourceLoader.exists(path):
					cache["%s_%s" % [kind, id]] = load(path)
