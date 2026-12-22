{
    "name": "DefaultLit",
    "stages": [
        {
            "stage": "vertex",
            "path": "shader/bin/postProcessVert.spv"
        },
        {
            "stage": "fragment",
            "path": "shader/bin/postProcessFrag.spv"
        }
    ],
    "parameters": [
        {
            "name": "postTex",
            "type": "texture2D",
	        "textureType": "Albedo",
            "set": 0,
            "binding": 1
        },
        {
            "name": "bloomTex",
            "type": "texture2D",
            "textureType": "Custom",
            "set": 0,
            "binding": 2
        }
    ]
}