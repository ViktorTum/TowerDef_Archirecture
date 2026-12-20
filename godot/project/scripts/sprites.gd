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
