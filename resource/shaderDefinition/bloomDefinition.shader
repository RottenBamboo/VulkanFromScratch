{
    "name": "BloomExtract",
    "stages": [
        {
            "stage": "vertex",
            "path": "shader/bin/postProcessVert.spv"
        },
        {
            "stage": "fragment",
            "path": "shader/bin/bloomFrag.spv"
        }
    ],
    "parameters": [
        {
            "name": "postTex",
            "type": "texture2D",
            "textureType": "Custom",
            "set": 0,
            "binding": 1
        }
    ]
}