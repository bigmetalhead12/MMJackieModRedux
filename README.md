<img width="4800" height="3400" alt="jackie_banner" src="docs/img/jackie_bannerv2.png" />

# Majora's Mask Recomp: Jackie Quilt Mod Redux

This mod replaces Link (human form) with my custom model of Jackie Quilt, a character from Eternal Return.

This Jackie model replaces only the player model of Link's human form. The model was designed to be (somewhat) accurate to the OoT/MM model aesthetic. The model also uses the Adult Link skeleton, with none of the animations altered.

This mod also contains a unique element: **real-time physics** for an alternative ponytail hairstyle and Cadet costume. Along with this feature, the mod also includes the HD texture option, full voice replacement, and minor text replacements.

(Click on the video to watch the demo on YouTube.)

[![Watch demo on youtube](https://img.youtube.com/vi/HPN09zgFMZE/hqdefault.jpg)](https://www.youtube.com/watch?v=HPN09zgFMZE)

# Update (3.0.0)
1. Moved the real-time physics system out into the standalone [Player Verlet Physics API](https://github.com/bigmetalhead12/MMPlayerVerletPhysAPI) (**__now required as a dependency__**).
2. Minor animation reset settings, audio, and dialogue bug fixes.

# Installation
This mod requires the **[Player Verlet Physics API](https://github.com/bigmetalhead12/MMPlayerVerletPhysAPI)** (along with its other Thunderstore dependencies: Magemods' Audio API ([original](https://github.com/magemods/mm-audio-api)/[modified](https://thunderstore.io/c/zelda-64-recompiled/p/MAA/Audio_API/)), [EZ Text Replacer API](https://thunderstore.io/c/zelda-64-recompiled/p/LT_Schmiddy/EZ_Text_Replacer_API/), and [ProxySaw's Custom Actor API](https://thunderstore.io/c/zelda-64-recompiled/p/ProxyMM/CustomActor/)).

To install this mod, follow the instructions:
1. Download the NRM file for this mod and its required dependencies.
2. Open MM Recomp and select the Mods page.
3. Click and drag the downloaded NRM files into the game.

# Toggleable Features
This mod gives you control over which features to activate or deactivate. After installing the NRM file into your Majora's Mask Recomp, you can toggle on/off the following features before starting the game:
*  **HD Textures** - This toggle lets you select between the *default low-res* textures or *HD textures*.
*  **Alternative Hairstyle** - This toggle lets you select between the *default hairstyle* or the *ponytail hairstyle*. Keep note that the ponytail hairstyle has real-time physics while the default hairstyle does not.
*  **Alternative Costume** - This toggle lets you select between the *default costume* or the *Cadet costume*. Keep note that the Cadet costume has real-time physics while the default costume does not. *Also note that because the physics of this costume uses a good amount of resources, this costume's performance may vary based on your PC's hardware.*
*  **Alternative Text** - This toggle lets you select between the *game's default texts* or the *slightly modified texts*. The slightly modified texts only changed the pronouns, titles, and few lines of text to match Jackie's character.

# Mod Template
This mod was created using [Wiseguy's MMRecompModTemplate](https://github.com/Zelda64Recomp/MMRecompModTemplate).

If you are new to MM Recomp Modding, it is crucial you understand how to work with this template before doing anything else. If you are able to build an NRM from this template on your machine, you are ready to mod the game.

# Further Reading
WARNING: Current documentation regarding real-time physics are currently not up to date. The documentation currently goes over the concepts used, but they do not cover the specific details of the current implementation.

This section includes the explanation of how this mod was constructed. I divided up the info to explain each key component of this mod separately. If you are new to MM modding and want to use this mod as learning material to make your own mod, or if you just want to know how this mod was made, feel free to read through this section.

This mod contains the following components: 
* [Model Modding](docs/MODEL.md)
* [Audio (voice) replacement](https://github.com/bigmetalhead12/MMJackieModRedux/blob/main/docs/AUDIOREPLACEMENT.md)
* [Text Replacement](docs/TEXTREPLACEMENT.md)
* [Real-Time Physics (Player VPhys Documentation)](https://bigmetalhead12.github.io/docs/PlayerVPhysAPI/)

# Player Verlet Physics API (Player VPhys)
The real-time physics system from this mod is now available as a standalone API so other modders can add hair, cloth, and other accessory physics to their own custom player models.

* [**Player Verlet Physics API (Player VPhys)**](https://github.com/bigmetalhead12/MMPlayerVerletPhysAPI)
* [**Player VPhys Documentation**](https://bigmetalhead12.github.io/docs/PlayerVPhysAPI/)

# What's Missing
* Fixing how some masks sit on Jackie's face

# Acknowledgements and Thanks
This project could not have been possible without the help of the MM Recomp and Zelda Decompilation communities. I would also like to specifically thank the following people:
- To **LT_Schmiddy**, for creating the EZTR API, providing coding help, and the continued support throughout the development of this project.
- To **Lime**, for suggesting Verlet Integration for this project, providing coding help, and the words of encouragement.
- To **ProxySaw**, for creating the CustomActor library and providing coding help.
- To **Magemods**, for creating the Audio API and making custom voice clips possible.
- To **kentonm**, for suggesting Verlet Integration, providing coding help, and helping me understand the inner mechanisms of Majora's Mask.
- To **Wiseguy**, for Majora's Mask Recomp and the Mod Template
- To **Darío**, for RT64 and helping with setting up the HD Texture Pack 
- To **Reonu** and **Bird of Light**, for providing modeling help.
- To **Neirn**, **danielryb**, **Fig**, **Dragorn421**, and **MelonSpeedruns** for providing various coding help.
- To **Dana the Elf**, for providing a guide on Flipbooks
- To **PxExYxTxOxN**, for the [guide on creating player models](https://www.youtube.com/watch?v=6Ji_12w5B1M)
- To **grubbz** and **El Regolante**, for sharing my work in their Discord community's Monthly Art Gallery
- To **Aquablaze** for extensively beta testing this mod
- To **Pikuma**, for the [guide on Verlet Integration](https://www.youtube.com/watch?v=-GWTDhOQU6M)

# Feedback
If you notice any mistakes or omissions in the documentation, please leave a comment to report the issues. Thanks! 👍
