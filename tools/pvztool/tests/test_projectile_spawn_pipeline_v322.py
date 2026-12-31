"""v322 plant projectile launch pipeline: source-contract regression guards.

These checks verify extraction boundaries and special-case preservation. They
are deliberately NOT gameplay integration or real-device frame-time tests.
"""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PLANTS = ROOT / "native" / "src" / "battle" / "battle_plants.c"


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for i in range(brace, len(source)):
        if source[i] == "{":
            depth += 1
        elif source[i] == "}":
            depth -= 1
            if depth == 0:
                return source[brace:i + 1]
    raise AssertionError("Unbalanced braces for " + signature)


class PlantProjectilePipelineContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = PLANTS.read_text(encoding="utf-8")
        cls.fn = {
            name: function_body(cls.source, "static " + ret + ("" if ret.endswith("*") else " ") + name + "(")
            for name, ret in (
                ("projectile_spawn_build_spec", "int"),
                ("projectile_spawn_find_slot", "Bullet *"),
                ("projectile_spawn_apply_shooter_overrides", "void"),
                ("projectile_spawn_init_payload", "void"),
                ("projectile_spawn_init_muzzle", "float"),
                ("projectile_spawn_setup_nutpult", "void"),
                ("projectile_spawn_find_magnet_target", "Zombie *"),
                ("projectile_spawn_setup_magnet", "void"),
                ("projectile_spawn_acquire_track_target", "void"),
                ("projectile_spawn_init_trajectory", "void"),
                ("projectile_spawn_split_cactus", "void"),
                ("fire_bullet_proj_lift", "void"),
                ("fire_bullet_proj", "void"),
                ("plant_fire_lane_hamburger", "void"),
                ("plant_fire_lane_hotdog", "void"),
                ("plant_fire_lane_hybrid_three", "void"),
                ("plant_fire_lane_corn_rotater", "void"),
                ("plant_fire_lane", "void"),
            )
        }

    def test_dispatcher_is_short_and_policy_free(self):
        body = self.fn["fire_bullet_proj_lift"]
        self.assertLess(len(body.splitlines()), 22)
        self.assertNotIn("strcmp(", body)
        self.assertNotIn("rndf(", body)
        self.assertNotIn("for (", body)

    def test_fire_order_preserves_random_draws_and_sound(self):
        body = self.fn["fire_bullet_proj_lift"]
        order = (
            "projectile_spawn_build_spec(",
            'audio_sfx_play_pick("ProjectileThrow", 2)',
            "projectile_spawn_find_slot(",
            "projectile_spawn_init_payload(",
            "projectile_spawn_init_muzzle(",
            "projectile_spawn_init_trajectory(",
            "projectile_spawn_split_cactus(",
        )
        offsets = [body.index(value) for value in order]
        self.assertEqual(offsets, sorted(offsets))

    def test_shot_resolution_once_before_pool_allocation(self):
        self.assertIn("return pb_shot(ptype, &spec->shot);", self.fn["projectile_spawn_build_spec"])
        self.assertEqual(self.fn["fire_bullet_proj_lift"].count("projectile_spawn_build_spec("), 1)

    def test_pool_uses_first_available_slot(self):
        body = self.fn["projectile_spawn_find_slot"]
        self.assertIn("i < BULLET_COUNT", body)
        self.assertIn("if (!ctx->world->bullets[i].used)", body)
        self.assertIn("return &ctx->world->bullets[i]", body)

    def test_payload_starts_with_zero_init(self):
        body = self.fn["projectile_spawn_init_payload"]
        # 2026-12-10：vampire_tag_shot(ctx, b) 插到了 memset 与 b->used = 1 之间，
        # 原来「两行必须相邻」的字面断言会误报。契约本意是「先整块清零、清零之前
        # 不写任何字段」，改成按位置断言，语义不变。
        memset_at = body.index("memset(b, 0, sizeof(*b));")
        used_at = body.index("b->used = 1;")
        self.assertLess(memset_at, used_at)
        self.assertNotIn("b->", body[:memset_at])
        self.assertIn("b->ptype = proj", body)
        self.assertIn("b->dmg = dmg", body)

    def test_shooter_flags_and_random_projectile_mutations(self):
        base = self.fn["projectile_spawn_init_payload"]
        override = self.fn["projectile_spawn_apply_shooter_overrides"]
        for token in (
            "pb_causes_weak_freeze(ptype)", "pb_shot_can_hit_air(ptype)",
            "pb_track_balloon_first(ptype)", "pb_cactus_air_first(ptype)",
            "projectile_spawn_apply_shooter_overrides(ctx, b, spec);",
        ):
            with self.subTest(token=token):
                self.assertIn(token, base)
        for token in (
            "PlantHypnoShroomShooter", "PlantSunPeashooter", "PlantSunCactus",
            "PlantJalapult", "JALAPULT_FIRE_CHANCE", "PlantPopcornpult",
            "IcePopcorn", "PlantCatTailTP", "PlantCabbageCob",
            "PlantPowShroom", "PlantMelonnut",
        ):
            with self.subTest(token=token):
                self.assertIn(token, override)
        # A refactor must not consume RNG for optional effects out of order.
        effects = ("JALAPULT_FIRE_CHANCE", "b->sunfire &&",
                   "PlantPopcornpult")
        positions = [override.index(token) for token in effects]
        self.assertEqual(positions, sorted(positions))

    def test_muzzle_preserves_anchor_mount_and_terrain(self):
        body = self.fn["projectile_spawn_init_muzzle"]
        for token in (
            "PLANT_ROOT_ANCHOR_ENABLE", "plant_anchor_of(",
            "plant_fire_lift_at(", "pb_plant_col_span(",
            "terrain_dx_cell(", "terrain_surface_dy_cell(",
            "spread_y0", "spread_y1", "terrain_lock",
            "row_has_highland_zombie(", "PlantSunflowerPea",
            "terrain_is_highland_cell(",
        ):
            with self.subTest(token=token):
                self.assertIn(token, body)
        self.assertLess(body.index("b->spread_y0"), body.index("row_has_highland_zombie("))
        geometry = (PLANTS.parent / "battle_geometry.h").read_text(encoding="utf-8")
        surface = function_body(geometry, "static inline float terrain_surface_dy_cell(")
        self.assertIn("terrain_dy_cell(", surface)
        self.assertIn("roof_dy_col(", surface)
        self.assertIn("return fire_lift;", body)

    def test_magnet_armor_priority_and_special_lob(self):
        find = self.fn["projectile_spawn_find_magnet_target"]
        magnet = self.fn["projectile_spawn_setup_magnet"]
        for token in ("z->armor", "abs(z->row - b->row) > 1", "battle_projectile_target_allowed"):
            self.assertIn(token, find)
        for token in ("MAG_STRIP_RATE", "battle_zombie_handle", "MagnetDisable",
                      'proj_by_name("Magnet")', "setup_catapult_lob("):
            self.assertIn(token, magnet)

    def test_tracking_preserves_nearest_euclidean_target(self):
        body = self.fn["projectile_spawn_acquire_track_target"]
        for token in ("GROUND_RIGHT_S", "dx * dx + dy * dy", "battle_zombie_handle",
                      "visual_rotation", "shot.speed"):
            self.assertIn(token, body)

    def test_route_precedence_and_straight_fallback(self):
        body = self.fn["projectile_spawn_init_trajectory"]
        # "shot.track" also appears in the common hit-spread setup above.
        # Route precedence is only meaningful inside the final dispatch chain.
        routes = body[body.index('if (!strcmp(d->saveName, "PlantNutpult"))'):]
        order = ("PlantNutpult", "PlantCornpultM", "shot.lob", "shot.track",
                 "b->vx = shot.speed * (float)b->dir")
        offsets = [routes.index(token) for token in order]
        self.assertEqual(offsets, sorted(offsets))
        for token in ("SUNCACTUS_PIERCE_HITS", "QXCACTUS_PIERCE_HITS",
                      "balloon_stop", "balloon_pass", "pierce_left",
                      "spec->lob_lift_extra", "projectile_spawn_setup_nutpult",
                      "projectile_spawn_setup_magnet"):
            self.assertIn(token, body)

    def test_explicit_volley_lift_has_no_shared_state(self):
        self.assertNotIn("s_lob_lift_extra", self.source)
        self.assertIn("float lob_lift_extra;", self.source)
        self.assertIn("spec->lob_lift_extra = lob_lift_extra;", self.fn["projectile_spawn_build_spec"])
        self.assertIn("spec->lob_lift_extra", self.fn["projectile_spawn_setup_magnet"])
        self.assertIn("spec->lob_lift_extra", self.fn["projectile_spawn_init_trajectory"])
        default_entry = self.fn["fire_bullet_proj"]
        self.assertIn("fire_bullet_proj_lift(", default_entry)
        self.assertIn("src_row, 0.0f", default_entry)
        lane = self.fn["plant_fire_lane"]
        self.assertIn('!strcmp(d->saveName, "PlantCabbageCobX")', lane)
        self.assertIn("(float)q * 120.0f", lane)
        self.assertIn("fire_bullet_proj_lift(ctx, row", lane)
        self.assertIn("lob_lift_extra, raised_cactus);", lane)

    def test_cactus_rise_is_carried_into_launch_height(self):
        lane = self.fn["plant_fire_lane"]
        muzzle = self.fn["projectile_spawn_init_muzzle"]
        self.assertIn("targets.air_only && pb_cactus_air_first(p->type)", lane)
        self.assertIn("spec->raised_cactus = raised_cactus;", self.fn["projectile_spawn_build_spec"])
        self.assertLess(muzzle.index("b->y -= S(rise);"), muzzle.index("b->fly_z = projectile_launch_z("))

    def test_special_lane_dispatch_precedes_generic_volley(self):
        body = self.fn["plant_fire_lane"]
        actions = (
            "if (hamburger)",
            "plant_fire_lane_hamburger(ctx, p, row, src_row, c, d);",
            "if (hotdog)",
            "plant_fire_lane_hotdog(ctx, p, row, src_row, c, d, targets);",
            'PlantThreeHybirdPeater',
            "plant_fire_lane_hybrid_three(ctx, p, row, src_row, c, d, targets);",
            "PlantCornRotater",
            "plant_fire_lane_corn_rotater(ctx, p, row, c, d, targets);",
            "if (targets.front)",
            "plant_grown_damage(p)",
        )
        positions = [body.index(value) for value in actions]
        self.assertEqual(positions, sorted(positions))
        self.assertEqual(body.count("plant_fire_lane_hamburger("), 1)
        self.assertEqual(body.count("plant_fire_lane_hotdog("), 1)
        self.assertEqual(body.count("plant_fire_lane_hybrid_three("), 1)
        self.assertEqual(body.count("plant_fire_lane_corn_rotater("), 1)
        # The special path must return: otherwise it fires again via the
        # generic per_lane loop, creating extra bullets and consuming RNG.
        for call in (
            "plant_fire_lane_hamburger(ctx, p, row, src_row, c, d);",
            "plant_fire_lane_hotdog(ctx, p, row, src_row, c, d, targets);",
            "plant_fire_lane_hybrid_three(ctx, p, row, src_row, c, d, targets);",
            "plant_fire_lane_corn_rotater(ctx, p, row, c, d, targets);",
        ):
            with self.subTest(call=call):
                self.assertIn(call + "\n        return;", body)
        self.assertNotIn("pb_hamburger_pick(", body)
        self.assertNotIn("plant_spawn_bullet_angled(", body)
        self.assertNotIn("QX_THREEPEATER_STAGGER", body)

    def test_hamburger_preserves_one_rng_pick_per_fire_event(self):
        body = self.fn["plant_fire_lane_hamburger"]
        self.assertIn("int damage = 20, butter = 0;", body)
        self.assertEqual(body.count("pb_hamburger_pick("), 1)
        self.assertIn("pb_hamburger_pick(&ctx->world->plant_rng_state, &damage, &butter)", body)
        self.assertLess(body.index("pb_hamburger_pick("), body.index("if (projectile > 0)"))
        self.assertEqual(body.count("fire_bullet_proj("), 1)
        self.assertIn("(float)damage, butter, src_row", body)
        self.assertNotIn("targets.front", body)

    def test_hotdog_preserves_butter_schedule_and_front_back_order(self):
        body = self.fn["plant_fire_lane_hotdog"]
        expected = (
            "p->burst_left == 6 || p->burst_left == 3",
            'proj_by_name(butter ? "Butter" : "Pea")',
            "butter ? 40.0f : 20.0f",
            "if (projectile <= 0) return;",
            "if (targets.front)",
            "p->type, 1, projectile, damage, butter, src_row",
            "if (targets.back)",
            "p->type, -1, projectile, damage, butter, src_row",
        )
        offsets = [body.index(value) for value in expected]
        self.assertEqual(offsets, sorted(offsets))
        self.assertEqual(body.count("fire_bullet_proj("), 2)
        self.assertNotIn("rndf(", body)

    def test_hybrid_three_preserves_per_row_projectile_mix(self):
        body = self.fn["plant_fire_lane_hybrid_three"]
        expected = (
            "if (!targets.front) return;",
            "int off   = row - src_row;",
            'proj_by_name("Pea")',
            'proj_by_name("SnowPea")',
            "if (off < 0)",
            "if (off == 0)",
            "else if (pea > 0)",
            "fire_bullet_proj_back(",
            "QX_THREEPEATER_STAGGER, src_row",
        )
        offsets = [body.index(value) for value in expected]
        self.assertEqual(offsets, sorted(offsets))
        self.assertIn("p->type, 1, snow, dmg, 0, src_row", body)
        self.assertEqual(body.count("fire_bullet_proj("), 3)
        self.assertEqual(body.count("fire_bullet_proj_back("), 1)
        self.assertNotIn("pb_shot_mix(", body)

    def test_corn_rotater_preserves_four_angled_shots_and_rng_order(self):
        body = self.fn["plant_fire_lane_corn_rotater"]
        expected = (
            "if (!targets.front) return;",
            "if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;",
            "if (!pb_shot(p->type, &ps)) return;",
            "float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;",
            "plant_fire_lift_at(ctx->world, row, c)",
            "pb_shot_can_hit_air(p->type)",
            'audio_sfx_play_pick("ProjectileThrow", 2)',
            "for (int i = 0; i < 4; i++)",
            "rndf(-S(50.0f), S(50.0f))",
            "rndf(300.0f, 400.0f)",
            "plant_spawn_bullet_angled(",
        )
        positions = [body.index(value) for value in expected]
        self.assertEqual(positions, sorted(positions))
        self.assertEqual(body.count("ctx->effects->rndf("), 2)
        self.assertEqual(body.count("plant_spawn_bullet_angled("), 1)
        self.assertIn("1.0f, 0.0f, ps.hitRadius, 4.0f, air_ok", body)
        self.assertNotIn("fire_bullet_proj(", body)

    def test_lane_helpers_stay_out_of_projectile_spawn_dispatcher(self):
        body = self.fn["fire_bullet_proj_lift"]
        for helper in ("plant_fire_lane_hamburger(", "plant_fire_lane_hotdog(",
                       "plant_fire_lane_hybrid_three(", "plant_fire_lane_corn_rotater("):
            self.assertNotIn(helper, body)
        self.assertLess(len(self.fn["plant_fire_lane"].splitlines()), 90)

    def test_no_orphan_block_comment_delimiters(self):
        """Catch truncated comments, e.g. a dangling '* ... */' after extraction."""
        src = self.source
        state = "code"
        i = 0
        line = 1
        while i < len(src):
            pair = src[i:i + 2]
            ch = src[i]
            if ch == "\n":
                line += 1
            if state == "code":
                if pair == "/*":
                    state = "block"
                    i += 2
                    continue
                if pair == "*/":
                    self.fail("Orphan block-comment closer at C line %d" % line)
                if pair == "//":
                    state = "line"
                    i += 2
                    continue
                if ch in ('"', "'"):
                    state = ch
            elif state == "block":
                if pair == "*/":
                    state = "code"
                    i += 2
                    continue
            elif state == "line":
                if ch == "\n":
                    state = "code"
            else:  # single-quoted char or double-quoted C string
                if ch == "\\":
                    i += 2
                    continue
                if ch == state:
                    state = "code"
            i += 1
        self.assertNotEqual(state, "block", "Unclosed C block comment")

    def test_nutpult_crit_keeps_rng_at_launch(self):
        body = self.fn["projectile_spawn_setup_nutpult"]
        self.assertIn("NUTPULT_CRIT_RATE", body)
        self.assertIn("NUTPULT_CRIT_SPEED", body)
        self.assertIn("NUTPULT_DROP_W", body)

    def test_cactus_duplicate_is_copied_after_flight(self):
        body = self.fn["projectile_spawn_split_cactus"]
        self.assertIn("QXCACTUS_SPLIT_CHANCE", body)
        self.assertIn("*nb = *b;", body)
        self.assertIn("memset(nb->hitmask, 0, sizeof(nb->hitmask));", body)
        self.assertIn("nb->terrain_y =", body)


if __name__ == "__main__":
    unittest.main()
