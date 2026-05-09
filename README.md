# POV-Ray Light Bleeding

A luminous bloom post-processor for high-dynamic range images. Color channel values in excess of 1.0 will be processed.

## macro `LightBleed (s_Image, uv_Spikes, Rotation, RSpike, Power, Tightness)`

Simulates diffraction spikes.

Arguments:

* `s_Image` - The source image filename. File types `.hdr` and `.exr` are accepted.
* `uv_Spikes` - A *uv* vector. The *u* component is the number of spikes. Since the spikes are symmetrical, an odd number will appear doubled. The *v* component is the number of “levels” of spikes: a value of 2 or more will add “filler” spikes.
* `Rotation` - The rotation of the spikes.
* `RSpike` - The radius of the spikes as a fraction of the larger dimension of the image.
* `Power` - How quickly the spikes fade from the bright center.
* `Tightness` - The concentration of the bright center. Higher values yield a tighter center; lower values yield a more broad glow.

More documentation to come.
