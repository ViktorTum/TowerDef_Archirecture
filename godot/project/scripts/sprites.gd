extends RefCounted

const FOLDER := "res://assets/kenney_td/"

static var cache := {}

static func texture(kind: String, type := "") -> Texture2D:
	var key := kind if type.is_empty() else "%s_%s" % [kind, type]
	if not cache.has(key):
		var path := FOLDER + key + ".png"
		if not ResourceLoader.exists(path):
			path = FOLDER + kind + "_default.png"
		cache[key] = load(path)
	return cache[key]

static func configure(level: Dictionary) -> void:
	cache.clear()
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
