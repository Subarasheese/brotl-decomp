# Inferred Symbols, Globals, and C++ Classes

High-confidence labels inferred from verified disassembly, ROM strings, GBA hardware registers, and GCC 2.9 ABI patterns. Machine-readable form lives in [`config/symbols.json`](../config/symbols.json).

## Functions

### GBA BIOS & Runtime
| Address | Name | Notes |
|---|---|---|
| `0x08024808` | `Bios_BgAffineSet` | `svc #0x0E` |
| `0x0802480C` | `Bios_CpuFastSet` | `svc #0x0C` |
| `0x08024810` | `Bios_CpuSet` | `svc #0x0B` |
| `0x08024814` | `Bios_Div` | `svc #0x06` |
| `0x08024818` | `Bios_LZ77UnCompVram` | `svc #0x12` |
| `0x0802481C` | `Bios_LZ77UnCompWram` | `svc #0x11` |
| `0x08024820` | `Bios_RLUnCompVram` | `svc #0x15` |
| `0x08024824` | `Bios_RLUnCompWram` | `svc #0x14` |
| `0x08024828` | `Bios_SoundBiasOff` | `r0 = 0; svc #0x19` |
| `0x08024830` | `Bios_SoundBiasOn` | `r0 = 1; svc #0x19` |
| `0x08024838` | `Bios_Sqrt` | `svc #0x08` |
| `0x0802483C` | `Bios_VBlankIntrWait` | `r2 = 0; svc #0x05` |
| `0x08024C88` | `__do_global_ctors` | Runs the 7 C++ constructors in `__CTOR_LIST__` (`0x08025520`) |
| `0x08024CD4` | `__main` | GCC 2.9 global C++ constructor guard invoking `__do_global_ctors` once |
| `0x0801E6B4` | `AgbMain` | C entry point: calls `__main`, sets `REG_WAITCNT`, initializes heap & IRQs, enters `main` |
| `0x0801EFD0` | `AtExit_RunHandlers` | Drains `g_atexitTable` in LIFO order, then tail-calls `0x08025518` |
| `0x0801F008` | `AtExit_Register` | Pushes callback onto `g_atexitTable` (max 32) |

### IWRAM ARM Engine Routines
| Address | Name | Notes |
|---|---|---|
| `0x03000000` | `Irq_Dispatch` | Master IRQ dispatcher reading `REG_IE`/`REG_IF` and tail-calling `g_irqHandlers[i]` |
| `0x03000294` | `Dma3_BlitTileRowsArm` | DMA3 row transfer loop (veneer `0x0800018C`) |
| `0x0300034C` | `Decomp_StreamA_Arm` | Byte-stream decompressor A (veneer `0x08000198`) |
| `0x030004A0` | `Decomp_StreamB_Arm` | Byte-stream decompressor B (veneer `0x0800019C`) |
| `0x030005E8` | `Buffer_CopyWordsAndBytesArm` | Word-and-trailing-byte buffer copy (veneer `0x080001A8`) |
| `0x0300065C` | `Sprite_BuildOamArm` | 5-arg OAM/sprite builder (veneer `0x080001B0`) |
| `0x03000A3C` | `Math_SqrtArm` | Integer square root (Thumb veneer `0x08000220`) |
| `0x03000B0C` | `Math_DivModArm` | Signed 32-bit div/mod returning `(r0=quot, r1=rem)` (veneer `0x08000236`) |
| `0x03000B1C` | `Math_DivModArmEntry` | Alternate entry into `Math_DivModArm` (veneer `0x0800022E`) |
| `0x03000CBC` | `strlen_arm` | Word-accelerated `strlen` (veneer `0x08000208`) |
| `0x03000D14` | `strcpy_arm` | Word-accelerated `strcpy` (veneer `0x0800020C`) |
| `0x03000D64` | `strncpy_arm` | Word-accelerated `strncpy` (veneer `0x08000210`) |
| `0x03000E40` | `strcat_arm` | Word-accelerated `strcat` (veneer `0x08000214`) |
| `0x03000EE4` | `strcmp_arm` | Word-accelerated `strcmp` (veneer `0x08000218`) |
| `0x03000F60` | `itoa_arm` | Signed integer-to-ASCII formatter via `Math_DivModArm` (veneer `0x0800021C`) |

### Engine, Input, Graphics, Math, Gameplay, & Audio
| Address | Name | Notes |
|---|---|---|
| `0x0800041C` | `Gfx_LoadAssetAndTransfer` | Decompresses asset via `Gfx_DecompressAsset`, waits VBlank, DMA3-transfers |
| `0x08000698` | `UIContainer_AddChild` | Calls `child->OnAttach(this)` (vtable `+0x08`) and appends to `children[]` |
| `0x080008B0` | `State_ResetArrays` | Zeroes 8+2 word arrays in state object and returns `this` |
| `0x080009C8` | `State_SetValueIfChanged` | Updates `prev`/`cur` and sets `dirty = 2` on change |
| `0x08000A08` | `LevelSkipMenu_Init` | Initializes debug Level Skip menu (`level skip`, `next section`, `next level`, `back`) |
| `0x08001514` | `Input_PollKeys` | Polls `REG_KEYINPUT` (`0x04000130`) into `g_keysHeld` / `g_keysPressed` |
| `0x08001544` | `Input_ClearPressedKeys` | Clears `g_keysPressed` |
| `0x08001550` | `FixedQ8_DistSq` | `(dx² + dy²) << 8` |
| `0x08001568` | `Math_ApproxOctagonalDist` | `max(|dx|, |dy|) + min(|dx|, |dy|) / 2` |
| `0x0800159C` | `FixedQ8_Sqrt` | Q8 fixed-point square root via `Bios_Sqrt` |
| `0x080015C0` | `FixedQ8_Div32` | `(a << 8) / b` via `Math_DivModArm` |
| `0x080015CC` | `FixedQ8_Mul32` | `(a * b) >> 8` |
| `0x080015D4` | `FixedQ8_Reciprocal16` | `(s16)(0x10000 / (s16)a)` |
| `0x080015EC` | `FixedQ8_Div16` | `(s16)(((s16)a << 8) / (s16)b)` |
| `0x08001604` | `FixedQ8_Mul` | `(s16)((a * b) >> 8)` |
| `0x08001614` | `Palette_FadeStep` | Per-channel RGB555 palette fade step |
| `0x0800191C` | `Rect_StrictlyContainsRect` | Returns 1 iff `Rect a` strictly contains `Rect b` on both axes (byte-matched) |
| `0x08001958` | `Rect_ContainsPoint` | Returns 1 iff `Point` is inside `[x, x+w) x [y, y+h)` (byte-matched) |
| `0x0800198C` | `Rect_OverlapsY` | Returns 1 iff two `Rect`s overlap on Y (byte-matched) |
| `0x080019B0` | `Rect_OverlapsX` | Returns 1 iff two `Rect`s overlap on X (byte-matched) |
| `0x080019D4` | `Rect_Overlaps` | Full 2D AABB overlap test on two `Rect`s |
| `0x080022AC` | `MainMenu_Init` | Builds main menu items; adds Gallery if `g_saveProfile` bit `0x80` is set |
| `0x080023DC` | `Menu_OnUp` | Moves menu selection up and forwards `'u'` to `CheatManager_PushKey` |
| `0x08002454` | `Menu_OnDown` | Moves menu selection down and forwards `'d'` to `CheatManager_PushKey` |
| `0x0800250C` | `Menu_OnRight` | Handles menu Right input and forwards `'r'` to `CheatManager_PushKey` |
| `0x08002544` | `Menu_OnLeft` | Handles menu Left input and forwards `'l'` to `CheatManager_PushKey` |
| `0x08002684` | `main` | Top-level `noreturn` game main loop |
| `0x0800273C` | `Gfx_DecompressAsset` | Dispatches header type 0 (DMA3), 1 (LZ77), 3 (RL) to VRAM/WRAM |
| `0x0800292C` | `Gfx_FlushBlendRegs` | Copies `g_blendRegsBuffer` (`0x02000564`) to `REG_BLDCNT`/`BLDALPHA`/`BLDY` |
| `0x08002948` | `StringTable_Get` | Returns ROM string pointer from 1-based `g_stringTable` (`0x08028940`) |
| `0x08002D7C` | `ModeMenuItem_OnSelect` | Stores selected game mode in `g_saveProfile->mode` (`+0x10`) |
| `0x08002DB4` | `ModeMenuItem_Init` | Initializes Select Mode item; checks `g_saveProfile` bits `0x01`/`0x02` |
| `0x08002ED4` | `ResetMemoryDialog_DrawWarning` | Draws the 3-line reset memory warning text via `StringTable_Get` |
| `0x080036E8` | `OutfitMenuItem_Init` | Initializes Select Outfit item; checks `g_saveProfile` bits `0x04..0x40` |
| `0x0800379C` | `OutfitMenuItem_OnSelect` | Stores selected outfit in `g_saveProfile->outfit` (`+0x14`) and closes menu |
| `0x08003A58` | `System_EnterSleepMode` | Forced-blank, waits 4 VBlanks, sets `REG_KEYCNT`, calls `Bios_Stop` (`svc #3`) |
| `0x08004354` | `CheatManager_Init` | Initializes `CheatManager` ring buffer, flags, and registers all 12 cheat sequences |
| `0x08004444` | `CheatManager_GetEnemyOverride` | Returns random enemy (cheat 10) or Enemy Swap archetype (cheats 2/3/4) |
| `0x080044E0` | `CheatManager_EvaluateAndApply` | Matches 7-byte cheat ring buffer against the 12 codes and dispatches cheat IDs 1..12 |
| `0x08004658` | `CheatManager_PushKey` | Polls keys; while L is held, appends button char to cheat ring buffer and evaluates |
| `0x080046A0` | `CheatManager_RegisterCode` | Registers a 7-char cheat code string and ID in `CheatManager` |
| `0x080046C4` | `CheatManager_GetRandomEnemy` | Selects a random enemy archetype from the 19-entry table at `0x08028D28` |
| `0x08004738` | `CheatManager_IsCheatActive` | Queries boolean cheat flags (1=Infinite Weapon, 10=Random Enemies, 11=Invincibility) |
| `0x08004964` | `DmaQueue_Enqueue` | Appends a 16-byte DMA descriptor `(src, dst, count, mode)` to `DmaQueue` |
| `0x08006AE8` | `Sprite_PlayAnim` | Sets sprite animation ID/mode, resets frame timer, clears finished flag |
| `0x080094AC` | `Dma3_TransferStrided` | Configures `REG_DMA3SAD/DAD/CNT` for 32-bit transfer |
| `0x0800A514` | `Sound_PlaySfx` | Plays a sound effect through `g_soundManager` (`0x020000E8`) |
| `0x0800A6B0` | `Irq_DisableVCountAndHBlank` | Clears VCount/HBlank IRQ bits in `REG_IE` and `REG_DISPSTAT` |
| `0x0800A6FC` | `Irq_EnableVCountAndHBlank` | Updates VCount/HBlank IRQ bits in `REG_IE` and `REG_DISPSTAT` |
| `0x0800AEB8` | `Input_KeyMaskToAscii` | Maps single-bit GBA button mask to ASCII (`'A','B','L','R','^','V','<','>'`) |
| `0x0800B25C` | `Font_MeasureTextHeight` | Counts `'\n'` lines × `font->lineHeight` (`+0x110`) |
| `0x0800BE14` | `Character_ApplyAttackHit` | Validates wall occlusion, calls defender `OnTakeDamage` (`+0x60`), sets `alreadyHit` bit `0x08` |
| `0x0800C68C` | `Character_DispatchHitboxAgainstLists` | Iterates target `EntityList` array (`+0x28`) and calls `EntityList_DispatchCollisions` |
| `0x0800C6B8` | `Character_CheckActiveAttackHitboxes` | Fetches bounding box (vtable `+0x30`) and calls `Character_DispatchHitboxAgainstLists` |
| `0x0800C80C` | `Character_TestHitboxOverlap` | Fetches bounding box (vtable `+0x30`) and tests overlap via `0x0800C7D4` |
| `0x0800CDFC` | `Character_CheckCollision` | `BaseCharacter` vtable `+0x50`: dispatches melee vs. projectile/special collision check |
| `0x0800CE28` | `Character_UpdateAttackHitboxes` | Dispatches active attack hitbox checks based on flags bit `0x04` |
| `0x0800CE48` | `Entity_GetWorldBounds` | Computes world-space 16-byte `Rect` from entity sprite frame bounds |
| `0x0800CE74` | `Entity_AddCenterOffset` | Queries entity bounds (vtable `+0x38`) and adds Q8 center offsets to `outVec` |
| `0x0800CEEC` | `Entity_IsOnScreen` | Tests `Entity_GetWorldBounds` against `g_cameraViewportRect` via `Rect_Overlaps` |
| `0x0800CFA4` | `Character_LoadSpriteBank` | Binds sprite bank pointer and sprite group index to `this->sprite` |
| `0x0800D7A4` | `Character_Update` | `BaseCharacter` vtable `+0x20`: registers character in active list and runs base tick |
| `0x0800DA64` | `Player_IsInvincible` | Returns 1 if invincibility timer is active or `CheatManager_IsCheatActive(11)` |
| `0x0800DB84` | `BaseCharacter_Init` | Constructor for `BaseCharacter` (vtable `0x087C1BE8`) |
| `0x0800DBCC` | `Player_Init` | Constructor for `Player` (vtable `0x087C1CE0`): loads Bruce sprite, outfit palette, faction `0x02` |
| `0x0800DD38` | `Player_OnFrameTick` | `Player` vtable `+0x78`: invincibility flash, death check, and state-machine tick |
| `0x0800E064` | `Player_ProcessInput` | `Player` vtable `+0x80`: dispatches player input/combat handlers across states `0..0x1D` |
| `0x0800E784` | `Player_GetOutfitPaletteId` | Maps `g_saveProfile->outfit` (`0..4`) to Bruce palette IDs (`0x66..0x6A`) |
| `0x08011308` | `Player_OnTakeDamage` | `Player` vtable `+0x60`: handles incoming hits, invincibility, damage, and game-over |
| `0x080123E4` | `Player_OnAttackHit` | `Player` vtable `+0x58`: decrements weapon durability (unless cheat 1) and handles impact |
| `0x080127E8` | `Player_SetAnim` | Stores active player animation ID at `this+0xB0` and starts playback |
| `0x08012C8C` | `Enemy_SetAnimBySlot` | Maps logical enemy/boss anim slot (`0..13`) via `archetype->animTable` to `Sprite_PlayAnim` |
| `0x08012DF8` | `Enemy_SetVerticalMotionPreset` | Applies vertical motion preset from `0x0802D6A8` to `this->motion + 0x10` |
| `0x08013010` | `Enemy_SetAttackDamage` | Scales attack damage by difficulty table (`0x0802D708`) and writes `this+0x08` |
| `0x08013DB8` | `Enemy_StartAttack` | Executes a `0x44`-byte enemy/boss attack descriptor (damage, SFX, lunge/jump, anim) |
| `0x08013F74` | `Enemy_OnAttackHit` | `Enemy`/`Boss` vtable `+0x58`: validates distance/height and calls `Character_ApplyAttackHit` |
| `0x08013FF8` | `Enemy_UpdateAttackHitboxes` | `Enemy`/`Boss` vtable `+0x70`: runs contact/attack hitbox checks and calls `Character_UpdateAttackHitboxes` |
| `0x080140D8` | `Enemy_TickAirborne` | Updates airborne enemy/boss state and handles landing transition |
| `0x08014264` | `Enemy_Init` | Constructor for `Enemy`/`Boss` (vtable `0x087C1DD8`); applies `CheatManager_GetEnemyOverride` |
| `0x08014470` | `Enemy_Update` | `Enemy`/`Boss` vtable `+0x20`: draws overhead health bar and chains to `Character_Update` |
| `0x08014510` | `Enemy_OnFrameTick` | `Enemy`/`Boss` vtable `+0x78`: death SFX, boss taunt SFX, and AI state switch |
| `0x080148F0` | `Enemy_ProcessAI` | `Enemy`/`Boss` vtable `+0x80`: dispatches enemy/boss AI state machine (`0..11`) |
| `0x08014BF8` | `EnemyArchetypes_GlobalInit` | C++ global ctor initializing all enemy and 7 boss archetype/moveset structs in EWRAM |
| `0x080189C0` | `Enemy_MoveForward` | Applies forward walk velocity from `archetype+0x1C` and sets walk anim |
| `0x08018A04` | `Enemy_MoveBackward` | Applies backward walk velocity from `archetype+0x1C` and sets reverse walk anim |
| `0x08018A78` | `Enemy_DropDown` | Starts downward drop/fall motion and airborne anim |
| `0x08018B00` | `Enemy_Jump` | Applies horizontal/vertical jump velocity from `archetype+0x28..0x3C` and sets jump anim |
| `0x08018BF0` | `Enemy_TickJump` | Updates mid-air enemy/boss jump physics and handles landing |
| `0x08018E94` | `Entity_CheckAABBOverlap` | Queries `GetBoundingBox` (vtable `+0x30`) on two entities and computes AABB overlap |
| `0x08018FF8` | `ActorEntity_Destroy` | Destructor for `ActorEntity` (vtable `0x087C1EA0`); frees `+0x48` and chains to base |
| `0x0801901C` | `ActorEntity_Init` | Constructor for `ActorEntity` (vtable `0x087C1EA0`); calls base ctor and clears flags |
| `0x0801A87C` | `EntityArray_DeleteAll` | Invokes virtual deleting destructor on every non-NULL entity in `EntityArray` |
| `0x0801A8B4` | `EntityArray_Remove` | Removes a specific `EntityBase*` from `EntityArray` via swap-with-last |
| `0x0801A904` | `EntityArray_RemoveAt` | Removes `EntityArray` element at `index` via swap-with-last |
| `0x0801A91C` | `EntityArray_Push` | Appends `EntityBase*` to `EntityArray` if `count < capacity` |
| `0x0801A93C` | `EntityArray_Clear` | Resets `EntityArray->count` (`+0x08`) to 0 (byte-matched) |
| `0x0801A944` | `EntityArray_Destroy` | Frees `EntityArray->items[]` via `operator_delete_array` and optionally deletes `this` |
| `0x0801A968` | `EntityArray_Init` | Allocates `capacity * 4` items buffer and clears `EntityArray` |
| `0x0801AAC4` | `EntityManager_DispatchAll` | Dispatches query/event across both `pendingAdd` and `active` `EntityArray`s |
| `0x0801AAE4` | `EntityManager_IsEmpty` | Returns 1 iff both `pendingAdd` and `active` `EntityArray`s have `count == 0` |
| `0x0801AB14` | `EntityList_DispatchCollisions` | Iterates `EntityList`, tests collision (vtable `+0x50`) and dispatches callback (`+0x58`) |
| `0x0801AB70` | `EntityManager_DeleteAllEntities` | Calls `EntityArray_DeleteAll` on both `pendingAdd` and `active` `EntityArray`s |
| `0x0801AB88` | `EntityList_UpdateActive` | Iterates `EntityList`, checks active (`+0x28`), sets `dirty=1`, invokes update (`+0x20`) |
| `0x0801ABD4` | `EntityManager_UpdateStride` | Stagger-updates active entities using `g_frameCounter % stride` |
| `0x0801AC24` | `EntityManager_Tick` | Calls `EntityManager_UpdateStride` then flushes pending/dead entities (`0x0801A988`) |
| `0x0801AC38` | `EntityManager_QueueAdd` | Queues entity into `EntityManager->pendingAdd` via `EntityArray_Push` |
| `0x0801AC44` | `EntityManager_Destroy` | Deletes all entities, destroys both `EntityArray`s, and optionally deletes `this` |
| `0x0801B548` | `Palette_ConvertRgb888ToRgb555` | Converts 24-bit RGB888 palette runs to 15-bit GBA RGB555 |
| `0x0801E624` | `Irq_SetHandler` | Atomically updates `g_irqHandlers[irq]` with `REG_IME` guarded |
| `0x0801E66C` | `Irq_DisableMaster` | Clears `REG_IME` (`0x04000208`) to 0 and returns 0 |
| `0x0801E678` | `Irq_InitTable` | Initializes IRQ handler table and `REG_IME` |
| `0x0801E6B0` | `Irq_DummyHandler` | Empty default IRQ handler stub referenced at `0x0801E6B1` |
| `0x0801E77C` | `Heap_Alloc` | Walks circular free-list at `g_heapHead` (`0x020056BC`) to allocate a block |
| `0x0801E8AC` | `Heap_Free` | Engine heap deallocator called by `Mem_Free` and `operator_delete` |
| `0x0801E918` | `Heap_Init` | Validates `size >= 20`, DMA3-clears heap region, initializes free-list header |
| `0x0801E9AC` | `FramePacer_Init` | Zeroes `g_framePacer` and its 6 callbacks, enables VBlank IRQ |
| `0x0801E9FC` | `FramePacer_Shutdown` | Disables VBlank IRQ and clears frame pacing state |
| `0x0801EA3C` | `FramePacer_UnregisterCallback` | Clears slot `idx` in `g_framePacer` VBlank callback table (`0x020056D8`) |
| `0x0801EA50` | `FramePacer_RegisterCallback` | Allocates first NULL slot in `g_framePacer` VBlank callback table (`0x020056D8`) |
| `0x0801EA7C` | `Frame_WaitVBlankAndPace` | Calls `Bios_VBlankIntrWait` and paces against `g_framePacer` |
| `0x0801EAE4` | `FramePacer_VBlankIrq` | VBlank IRQ handler: clears `REG_IME`, acks `REG_BIOS_IF`, dispatches callbacks |
| `0x0801EF50` | `operator_delete_array` | C++ `__builtin_vec_delete` wrapper calling `Heap_Free` (`0x0801E8AC`) |
| `0x0801EF5C` | `Mem_Free` | Engine heap deallocator wrapper |
| `0x0801EF68` | `operator_delete` | C++ `__builtin_delete` wrapper calling `Heap_Free` (`0x0801E8AC`) |
| `0x0801EF74` | `Mem_Alloc` | C++ `operator new` / engine heap allocator |
| `0x0801F410` | `gax2_new` | Shin'en GAX Engine v2.35 init (asserts `"GAX2_NEW"` / `"PARAMS ARG IS NULL"`) |
| `0x0801F7EC` | `gax_hw_sound_init` | GAX DirectSound hardware init (`DMA1`/`DMA2`, `SOUNDCNT_X`, `SOUNDBIAS`, `FIFO_A/B`) |
| `0x0801F8F8` | `gax2_init` | Shin'en GAX Engine v2.35 mixer/reverb init (asserts `"GAX2_INIT"`) |
| `0x080202B0` | `gax2_jingle` | Shin'en GAX Engine v2.35 jingle playback (asserts `"GAX2_JINGLE"`) |
| `0x08020484` | `gax_irq` | Shin'en GAX Engine v2.35 audio IRQ handler (asserts `"GAX_IRQ"`) |
| `0x080205B8` | `gax_fx` | Shin'en GAX Engine v2.35 FX/speech trigger (asserts `"GAX_FX"`) |
| `0x08020834` | `gax_alloc_fx_channel` | GAX FX channel allocator (456 B pure-C byte-matched) |
| `0x08020BA8` | `gax2_fx` | Shin'en GAX Engine v2.35 FX parameter trigger (asserts `"GAX2_FX"`) |
| `0x08020FE4` | `gax_error` | Noreturn crash screen; waits for Start then calls `svc #0` (`SoftReset`) |
| `0x080211B0` | `gax2_new_fx` | Shin'en GAX Engine v2.35 FX parameter struct init (asserts `"GAX2_NEW_FX"`) |
| `0x080211E4` | `gax_hw_sound_stop` | Disables GAX DirectSound channels in `SOUNDCNT_H` and stops `DMA1`/`DMA2` |
| `0x0802393C` | `gax_mix_block` | GAX sound engine block mixer using `sp`-swap 80-byte burst copy |
| `0x080240D4` | `gax_mix_add_sample` | GAX inline-ARM resampled `s8`→`s16` additive sample mixer |
| `0x08024118` | `gax_gsm_lpc_synth` | GAX inline-ARM GSM/LPC synthesis filter with saturation |
| `0x08024310` | `gax_mix_arm_mode0` | GAX ROM ARM audio mixer helper 0 |
| `0x08024354` | `gax_mix_arm_mode1` | GAX ROM ARM audio mixer helper 1 (PC-relative lookup table) |
| `0x0802441C` | `gax_mix_arm_mode2` | GAX ROM ARM audio mixer helper 2 |
| `0x080244F8` | `gax_mix_channel_arm` | GAX 3-mode ROM ARM channel mixer with PC-relative switch table |
| `0x08024630` | `gax_umull_hi` | GAX ARM `umull` helper returning high 32 bits of 32×32 product |
| `0x08024644` | `gax_mix_4ch` | GAX IWRAM-relocated 4-channel ARM mixer template (268 B byte-matched) |
| `0x08024750` | `gax_mix_2ch` | GAX IWRAM-relocated 2-channel ARM mixer template (184 B byte-matched) |
| `0x080249BC` | `Eeprom_DmaTransfer` | Configures `REG_WAITCNT` and runs 16-bit DMA3 transfer to/from `0x0D000000` |
| `0x08024A3C` | `Eeprom_ReadBlock` | Sends 6/14-bit EEPROM read request and reads 64-bit block |
| `0x08024AEC` | `Eeprom_WriteBlock` | Sends 6/14-bit EEPROM write bitstream + 64 data bits and polls `0x0D000000 & 1` |
| `0x08024BC8` | `Eeprom_VerifyBlock` | Reads back an EEPROM block and compares against expected 8 bytes |
| `0x08024C20` | `Eeprom_WriteAndVerify` | Writes and verifies an EEPROM block with up to 3 attempts |
| `0x080252A0` | `MotionAxis_Configure` | 5-arg helper setting `(vel, accel, maxVel, flip)` on a character motion axis |
| `0x080253FC` | `Rect_Init` | Writes 4 consecutive 32-bit fields `(r1, r2, r3, arg5)` to `r0` |

## Globals
| Address | Name | Type | Notes |
|---|---|---|---|
| `0x0200002C` | `g_frameCounter` | `u32` | Monotonic gameplay frame counter (`EntityManager_UpdateStride`, timers) |
| `0x0200005C` | `g_cheatManager` | `CheatManager*` | Global `CheatManager` singleton (`CheatManager_Init` at `0x08004354`) |
| `0x020000A4` | `g_saveProfile` | `SaveProfile*` | Active save/unlock profile (`+0x00` unlock bitmask, `+0x10` mode, `+0x14` outfit) |
| `0x020000AC` | `g_player` | `Player*` | Global pointer to active `Player` entity (camera, HUD, enemy targeting, triggers) |
| `0x020000E8` | `g_soundManager` | `SoundManager*` | Global pointer to game sound manager (`Sound_PlaySfx`) |
| `0x02000100` | `g_cameraViewportRect` | `Rect*` | Pointer to current camera viewport `Rect` (`Entity_IsOnScreen`) |
| `0x02000130` | `g_atexitCount` | `int` | Count of entries in `g_atexitTable` |
| `0x0200015C` | `g_keysHeld` | `u32` | Currently held GBA buttons |
| `0x02000160` | `g_keysPressed` | `u32` | Newly pressed GBA buttons this frame |
| `0x02000564` | `g_blendRegsBuffer` | `BlendRegsBuffer` | Shadow buffer for `REG_BLDCNT`/`BLDALPHA`/`BLDY` |
| `0x020056BC` | `g_heapHead` | `void*` | Pointer to circular engine heap free-list header |
| `0x020056C8` | `g_framePacer` | `FramePacer` | Frame pacing struct (`vblankCount`, `nextTarget`, `frameStep`, `enabled`) |
| `0x020056F0` | `g_atexitTable` | `void (*[32])(void)` | Registered `atexit` callbacks |
| `0x02005784` | `g_gaxCtx` | `GaxCtx*` | Global pointer to Shin'en GAX Engine v2.35 runtime context |
| `0x03001010` | `g_irqHandlers` | `void (*[14])(void)` | 14 GBA IRQ handler pointers (copied from `0x087C3530` at boot) |
| `0x08025520` | `__CTOR_LIST__` | `void (*const [9])(void)` | 7 GCC C++ global constructors |
| `0x08028944` | `g_stringTable` | `const char *const []` | ROM UI/dialogue string table (1-based via `0x08028940` in `StringTable_Get`) |
| `0x08028C98` | `g_cheatCodeStrings` | `const char[14][8]` | 14 7-character cheat button sequences (`'aaaaaaa'`, `'udlrudl'`, etc.) |
| `0x08028D08` | `g_bossArchetypeTable` | `const EnemyArchetype *const [8]` | 8-entry table of boss archetype structs in EWRAM (7 unique bosses) |

## C++ Classes & Structs
- **`EntityBase`** (`vptr` at `+0x50`, GCC 2.9 vtables starting at `0x087C0CF8`): core gameplay entity/actor hierarchy. Identified virtual slots include `+0x20`/`+0x28` active/update checks (`0x0801AB88`), `+0x30` `GetBoundingBox(Rect* out)` (`0x08018E94`), `+0x38` position/offset (`0x0800CE74`), and `+0x50`/`+0x58` collision/interaction hooks (`0x0801AB14`).
- **`UIElementBase`** (`vptr` at `+0x1C`, GCC 2.9 vtables starting at `0x087C0938`): UI/screen widget hierarchy. `0x08000698` attaches a child widget by invoking vtable slot `+0x08` (`OnAttach(parent)`) and appending to `parent->children[parent->count++]`.
- **`Font`**: text font struct with `int lineHeight` at `+0x110`.
- **`FramePacer`**: singleton at `0x020056C8` (`+0x00 vblankCount`, `+0x04 nextTarget`, `+0x08 frameStep`, `+0x0C enabled`).
- **`EntityList`**: container of `EntityBase*` pointers (`+0x00 array`, `+0x08 dirty`) used by `EntityList_DispatchCollisions` and `EntityList_UpdateActive`.
- **`DmaQueue`**: 16-byte DMA descriptor queue (`+0x0000 entries[]`, `+0x2000 count`) populated by `DmaQueue_Enqueue`.
