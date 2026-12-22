{
    "name": "BloomBlur",
    "stages": [
        {
            "stage": "vertex",
            "path": "shader/bin/postProcessVert.spv"
        },
        {
            "stage": "fragment",
            "path": "shader/bin/bloomBlurFrag.spv"
        }
    ],
    "parameters": [
        {
            "name": "bloomTex",
            "type": "texture2D",
            "textureType": "Custom",
            "set": 0,
            "binding": 1
        }
    ]
}