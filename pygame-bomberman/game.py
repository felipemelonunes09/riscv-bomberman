from __future__ import annotations

from collections import deque
from dataclasses import dataclass, field
import random

import pygame

from config import (
    ACTIVE_ENEMY_BOMB_LIMIT,
    ASSET_DIR,
    BLAST_RADIUS,
    BOMB_COOLDOWN,
    BOMB_FUSE,
    COLOR_BACKGROUND,
    COLOR_SHADOW,
    COLOR_TEXT,
    ENEMY_BOMB_COOLDOWN,
    ENEMY_BOMB_LIMIT,
    ENEMY_SPEED,
    ENEMY_STAGE_2_SPEED,
    EXPLOSION_DURATION,
    INTRO_DURATION,
    MAP_HEIGHT,
    MAP_OFFSET_Y,
    MAP_WIDTH,
    MAX_ENEMIES,
    PLAYER_BOMB_LIMIT,
    PLAYER_SPEED,
    SCREEN_HEIGHT,
    SCREEN_WIDTH,
    STAGE_1_ENEMIES,
    STAGE_2_ENEMIES,
    STAGE_2_INTRO_DURATION,
    TILE_SIZE,
)


DIRECTIONS = {
    "up": (0, -1),
    "down": (0, 1),
    "left": (-1, 0),
    "right": (1, 0),
}

PIXEL_FONT = {
    " ": ("00000",) * 7,
    "!": ("00100", "00100", "00100", "00100", "00100", "00000", "00100"),
    "/": ("00001", "00010", "00100", "00100", "01000", "10000", "00000"),
    "1": ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
    "2": ("01110", "10001", "00001", "00010", "00100", "01000", "11111"),
    ":": ("00000", "00100", "00100", "00000", "00100", "00100", "00000"),
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "C": ("01111", "10000", "10000", "10000", "10000", "10000", "01111"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "G": ("01111", "10000", "10000", "10111", "10001", "10001", "01110"),
    "I": ("11111", "00100", "00100", "00100", "00100", "00100", "11111"),
    "M": ("10001", "11011", "10101", "10101", "10001", "10001", "10001"),
    "N": ("10001", "11001", "11001", "10101", "10011", "10011", "10001"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    "R": ("11110", "10001", "10001", "11110", "10100", "10010", "10001"),
    "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
    "T": ("11111", "00100", "00100", "00100", "00100", "00100", "00100"),
    "U": ("10001", "10001", "10001", "10001", "10001", "10001", "01110"),
    "V": ("10001", "10001", "10001", "10001", "10001", "01010", "00100"),
    "W": ("10001", "10001", "10001", "10101", "10101", "10101", "01010"),
}


@dataclass
class Player:
    x: float
    y: float
    direction: str = "right"
    animation_time: float = 0.0
    bomb_cooldown: float = 0.0
    moving: bool = False
    alive: bool = True
    bomb_grace: set[int] = field(default_factory=set)


@dataclass
class Enemy:
    identifier: int
    x: float
    y: float
    direction: str
    animation_time: float = 0.0
    bomb_cooldown: float = 0.0
    target_tile: tuple[int, int] | None = None
    escape_path: deque[tuple[int, int]] = field(default_factory=deque)
    bomb_grace: set[int] = field(default_factory=set)
    active: bool = True


@dataclass
class Bomb:
    identifier: int
    owner: int
    tile: tuple[int, int]
    timer: float = 0.0


@dataclass
class Explosion:
    cells: set[tuple[int, int]]
    timer: float = 0.0


class Assets:
    def __init__(self) -> None:
        self.player = self._load_walk(ASSET_DIR / "walk")
        self.enemy = self._load_walk(ASSET_DIR / "enemies" / "walk")
        self.dead = [
            self._load(ASSET_DIR / "dead" / f"{frame}.png")
            for frame in range(1, 8)
        ]
        self.bombs = [
            self._load(ASSET_DIR / "items" / "bomb" / f"bomb_{frame}.png")
            for frame in range(1, 5)
        ]
        self.explosions = [
            self._load(
                ASSET_DIR / "items" / "explosion" / f"explosion_{frame}.png"
            )
            for frame in range(1, 8)
        ]
        self.tiles = {
            "B": self._load(ASSET_DIR / "tiles" / "brick.png"),
            "G": self._load(ASSET_DIR / "tiles" / "floor_grass.png"),
            "S": self._load(ASSET_DIR / "tiles" / "floor_stone.png"),
            "W": self._load(ASSET_DIR / "tiles" / "wall.png"),
        }
        self.stage_2_tiles = {
            tile: self._tint(surface, color)
            for tile, surface, color in (
                ("B", self.tiles["B"], (150, 105, 190)),
                ("G", self.tiles["G"], (65, 145, 155)),
                ("S", self.tiles["S"], (110, 145, 185)),
                ("W", self.tiles["W"], (65, 90, 135)),
            )
        }
        self.logo = self._load(ASSET_DIR / "logo" / "logo.png")
        self.exit_door = self._build_exit_door()

    @staticmethod
    def _load(path) -> pygame.Surface:
        return pygame.image.load(str(path)).convert_alpha()

    def _load_walk(self, root) -> dict[str, list[pygame.Surface]]:
        return {
            direction: [
                self._load(root / direction / f"{frame}.png")
                for frame in range(1, 4)
            ]
            for direction in DIRECTIONS
        }

    @staticmethod
    def _tint(surface: pygame.Surface, color: tuple[int, int, int]) -> pygame.Surface:
        tinted = surface.copy()
        tinted.fill(color, special_flags=pygame.BLEND_RGB_MULT)
        return tinted

    @staticmethod
    def _build_exit_door() -> pygame.Surface:
        surface = pygame.Surface((TILE_SIZE, TILE_SIZE), pygame.SRCALPHA)
        pygame.draw.rect(surface, (96, 54, 24), (3, 3, 10, 13))
        pygame.draw.rect(surface, (232, 174, 76), (4, 4, 8, 11), 1)
        pygame.draw.rect(surface, (48, 34, 32), (5, 6, 6, 8))
        surface.set_at((9, 10), (255, 224, 120, 255))
        return surface


class Game:
    def __init__(self) -> None:
        self.assets = Assets()
        self.random = random.Random()
        self.state = "title"
        self.state_timer = 0.0
        self.stage = 1
        self.map: list[list[str]] = []
        self.player = Player(TILE_SIZE, MAP_OFFSET_Y + TILE_SIZE)
        self.enemies: list[Enemy] = []
        self.bombs: list[Bomb] = []
        self.explosions: list[Explosion] = []
        self.exit_tile = (-1, -1)
        self.exit_revealed = False
        self.camera_x = 0
        self.camera_y = 0
        self.next_bomb_id = 1

    def handle_event(self, event: pygame.event.Event) -> None:
        if event.type != pygame.KEYDOWN:
            return

        if self.state == "title" and event.key in (
            pygame.K_RETURN,
            pygame.K_SPACE,
            pygame.K_z,
        ):
            self.random.seed()
            self._begin_stage(1)
        elif self.state in ("game_over", "victory") and event.key in (
            pygame.K_RETURN,
            pygame.K_SPACE,
            pygame.K_z,
            pygame.K_r,
        ):
            self.state = "title"
            self.state_timer = 0.0
        elif self.state == "playing" and event.key in (
            pygame.K_SPACE,
            pygame.K_z,
        ):
            self._place_player_bomb()

    def update(self, dt: float) -> None:
        self.state_timer += dt

        if self.state in ("title", "victory"):
            return
        if self.state == "stage_intro":
            duration = INTRO_DURATION if self.stage == 1 else STAGE_2_INTRO_DURATION
            if self.state_timer >= duration:
                self.state = "playing"
                self.state_timer = 0.0
            return
        if self.state == "game_over":
            return

        self._update_player(dt)
        self._update_enemies(dt)
        if self.state != "playing":
            return

        self._update_bombs(dt)
        self._update_explosions(dt)
        self._apply_damage()
        if self.state != "playing":
            return

        if not any(enemy.active for enemy in self.enemies):
            if self.stage == 1:
                self._begin_stage(2)
                return
            if self.exit_revealed and self._entity_tile(self.player) == self.exit_tile:
                self.state = "victory"
                self.state_timer = 0.0

    def draw(self, surface: pygame.Surface) -> None:
        surface.fill((0, 0, 0))
        if self.state == "title":
            self._draw_title(surface)
            return
        if self.state == "stage_intro":
            self._draw_centered(surface, f"STAGE {self.stage}", SCREEN_HEIGHT // 2)
            return

        self._update_camera()
        surface.fill(COLOR_BACKGROUND)
        self._draw_map(surface)
        self._draw_placeables(surface)
        self._draw_entities(surface)

        if self.state == "game_over":
            overlay = pygame.Surface((SCREEN_WIDTH, SCREEN_HEIGHT), pygame.SRCALPHA)
            overlay.fill((0, 0, 0, 145))
            surface.blit(overlay, (0, 0))
            self._draw_centered(surface, "GAME OVER", SCREEN_HEIGHT // 2 - 6)
            self._draw_centered(
                surface,
                "ENTER PARA REINICIAR",
                SCREEN_HEIGHT // 2 + 14,
                scale=1,
            )
        elif self.state == "victory":
            overlay = pygame.Surface((SCREEN_WIDTH, SCREEN_HEIGHT), pygame.SRCALPHA)
            overlay.fill((0, 0, 0, 165))
            surface.blit(overlay, (0, 0))
            self._draw_centered(surface, "VOCE VENCEU!", SCREEN_HEIGHT // 2 - 6)
            self._draw_centered(
                surface,
                "ENTER PARA REINICIAR",
                SCREEN_HEIGHT // 2 + 14,
                scale=1,
            )

    def _begin_stage(self, stage: int) -> None:
        self.stage = stage
        self.map = self._build_map(stage)
        self.player = Player(TILE_SIZE, MAP_OFFSET_Y + TILE_SIZE)
        self.bombs = []
        self.explosions = []
        self.exit_revealed = False
        self.next_bomb_id = 1
        enemy_count = STAGE_2_ENEMIES if stage >= 2 else STAGE_1_ENEMIES
        self.enemies = self._spawn_enemies(enemy_count)
        self.state = "stage_intro"
        self.state_timer = 0.0
        self.camera_x = 0
        self.camera_y = 0

    def _build_map(self, stage: int) -> list[list[str]]:
        brick_chance = 0.42 if stage >= 2 else 0.35
        game_map = [["G" for _ in range(MAP_WIDTH)] for _ in range(MAP_HEIGHT)]

        for y in range(MAP_HEIGHT):
            for x in range(MAP_WIDTH):
                if x in (0, MAP_WIDTH - 1) or y in (0, MAP_HEIGHT - 1):
                    game_map[y][x] = "W"
                elif x <= 2 and y <= 2:
                    game_map[y][x] = "G"
                elif (
                    stage == 1
                    and x % 2 == 0
                    and y % 2 == 0
                    or stage >= 2
                    and x % 2 != 0
                    and y % 2 != 0
                ):
                    game_map[y][x] = "S"
                elif self.random.random() < brick_chance:
                    game_map[y][x] = "B"

        reserve_x = MAP_WIDTH - 3
        reserve_y = 1 + (STAGE_2_ENEMIES - 1) * 2 + 1
        for y in range(1, min(reserve_y + 1, MAP_HEIGHT - 1)):
            for x in range(reserve_x - 2, min(reserve_x + 2, MAP_WIDTH - 1)):
                game_map[y][x] = "G"

        bricks = [
            (x, y)
            for y in range(1, MAP_HEIGHT - 1)
            for x in range(1, MAP_WIDTH - 1)
            if game_map[y][x] == "B"
        ]
        if not bricks:
            game_map[3][3] = "B"
            bricks.append((3, 3))
        self.exit_tile = self.random.choice(bricks)
        return game_map

    def _spawn_enemies(self, count: int) -> list[Enemy]:
        candidates = [
            (x, y)
            for y in range(1, MAP_HEIGHT - 1)
            for x in range(1, MAP_WIDTH - 1)
            if self.map[y][x] == "G" and abs(x - 1) + abs(y - 1) >= 3
        ]
        self.random.shuffle(candidates)
        enemies = []
        for identifier, tile in enumerate(candidates[:count]):
            x, y = tile
            enemies.append(
                Enemy(
                    identifier=identifier,
                    x=x * TILE_SIZE,
                    y=MAP_OFFSET_Y + y * TILE_SIZE,
                    direction=self.random.choice(tuple(DIRECTIONS)),
                    bomb_cooldown=self.random.random() * ENEMY_BOMB_COOLDOWN,
                )
            )
        return enemies

    def _spawn_enemy_at_exit(self) -> None:
        if len([enemy for enemy in self.enemies if enemy.active]) >= MAX_ENEMIES:
            return

        origin_x, origin_y = self.exit_tile
        for radius in range(3):
            candidates = (
                [(origin_x, origin_y)]
                if radius == 0
                else [
                    (origin_x, origin_y - radius),
                    (origin_x + radius, origin_y),
                    (origin_x, origin_y + radius),
                    (origin_x - radius, origin_y),
                ]
            )
            self.random.shuffle(candidates)
            for tile in candidates:
                if not self._tile_is_open(tile) or self._bomb_at(tile):
                    continue
                if tile in self._occupied_enemy_tiles():
                    continue
                identifier = max(
                    (enemy.identifier for enemy in self.enemies), default=-1
                ) + 1
                self.enemies.append(
                    Enemy(
                        identifier=identifier,
                        x=tile[0] * TILE_SIZE,
                        y=MAP_OFFSET_Y + tile[1] * TILE_SIZE,
                        direction=self.random.choice(tuple(DIRECTIONS)),
                        bomb_cooldown=ENEMY_BOMB_COOLDOWN,
                    )
                )
                return

    def _update_player(self, dt: float) -> None:
        player = self.player
        player.bomb_cooldown = max(0.0, player.bomb_cooldown - dt)
        keys = pygame.key.get_pressed()
        dx = 0.0
        dy = 0.0

        if keys[pygame.K_LEFT] or keys[pygame.K_a]:
            dx = -PLAYER_SPEED * dt
            player.direction = "left"
        elif keys[pygame.K_RIGHT] or keys[pygame.K_d]:
            dx = PLAYER_SPEED * dt
            player.direction = "right"
        elif keys[pygame.K_UP] or keys[pygame.K_w]:
            dy = -PLAYER_SPEED * dt
            player.direction = "up"
        elif keys[pygame.K_DOWN] or keys[pygame.K_s]:
            dy = PLAYER_SPEED * dt
            player.direction = "down"

        old_x = player.x
        old_y = player.y
        self._move_player_axis(player, dx, 0.0)
        self._move_player_axis(player, 0.0, dy)
        player.moving = player.x != old_x or player.y != old_y
        if player.moving:
            player.animation_time += dt
        else:
            player.animation_time = 0.0
        self._update_bomb_grace(player)

    def _move_player_axis(self, player: Player, dx: float, dy: float) -> None:
        next_x = player.x + dx
        next_y = player.y + dy
        if not self._position_is_blocked(player, next_x, next_y):
            player.x = next_x
            player.y = next_y

    def _update_enemies(self, dt: float) -> None:
        for enemy in self.enemies:
            if not enemy.active:
                continue

            enemy.bomb_cooldown = max(0.0, enemy.bomb_cooldown - dt)
            if enemy.target_tile is None:
                self._choose_enemy_action(enemy)

            if enemy.target_tile is not None:
                speed = ENEMY_STAGE_2_SPEED if self.stage >= 2 else ENEMY_SPEED
                self._move_enemy_to_target(enemy, speed * dt)
                enemy.animation_time += dt
            self._update_bomb_grace(enemy)

            if self._entity_rect(enemy).colliderect(self._entity_rect(self.player)):
                self._kill_player()
                return

    def _choose_enemy_action(self, enemy: Enemy) -> None:
        current = self._entity_tile(enemy)
        if enemy.escape_path:
            enemy.target_tile = enemy.escape_path.popleft()
            self._face_tile(enemy, enemy.target_tile)
            return

        if self._enemy_should_place_bomb(enemy, current):
            escape_path = self._find_escape_path(enemy, current)
            if escape_path:
                self._place_enemy_bomb(enemy, current, escape_path)
                enemy.target_tile = enemy.escape_path.popleft()
                self._face_tile(enemy, enemy.target_tile)
                return

        next_tile = self._find_chase_step(enemy, current)
        if next_tile is not None:
            enemy.target_tile = next_tile
            self._face_tile(enemy, next_tile)

    def _move_enemy_to_target(self, enemy: Enemy, distance: float) -> None:
        target_x = enemy.target_tile[0] * TILE_SIZE
        target_y = MAP_OFFSET_Y + enemy.target_tile[1] * TILE_SIZE
        dx = target_x - enemy.x
        dy = target_y - enemy.y
        remaining = abs(dx) + abs(dy)

        if remaining <= distance:
            enemy.x = float(target_x)
            enemy.y = float(target_y)
            enemy.target_tile = None
            return

        if dx:
            enemy.x += distance if dx > 0 else -distance
        elif dy:
            enemy.y += distance if dy > 0 else -distance

    def _find_chase_step(
        self,
        enemy: Enemy,
        start: tuple[int, int],
    ) -> tuple[int, int] | None:
        target = self._entity_tile(self.player)
        queue = deque([start])
        previous: dict[tuple[int, int], tuple[int, int] | None] = {start: None}
        occupied = self._occupied_enemy_tiles(enemy.identifier)

        while queue:
            tile = queue.popleft()
            if tile == target:
                break
            for neighbor in self._neighbors(tile):
                if neighbor in previous or neighbor in occupied:
                    continue
                if not self._tile_is_open(neighbor) or self._bomb_at(neighbor):
                    continue
                if self._tile_is_dangerous(neighbor):
                    continue
                previous[neighbor] = tile
                queue.append(neighbor)

        if target in previous:
            step = target
            while previous[step] not in (None, start):
                step = previous[step]
            return step if step != start else None

        options = [
            tile
            for tile in self._neighbors(start)
            if self._tile_is_open(tile)
            and not self._bomb_at(tile)
            and tile not in occupied
            and not self._tile_is_dangerous(tile)
        ]
        if not options:
            return None
        best_distance = min(
            abs(tile[0] - target[0]) + abs(tile[1] - target[1])
            for tile in options
        )
        best = [
            tile
            for tile in options
            if abs(tile[0] - target[0]) + abs(tile[1] - target[1])
            == best_distance
        ]
        return self.random.choice(best)

    def _enemy_should_place_bomb(
        self,
        enemy: Enemy,
        tile: tuple[int, int],
    ) -> bool:
        if enemy.bomb_cooldown > 0.0 or self._bomb_at(tile):
            return False
        if sum(bomb.owner >= 0 for bomb in self.bombs) >= ACTIVE_ENEMY_BOMB_LIMIT:
            return False
        if sum(bomb.owner == enemy.identifier for bomb in self.bombs) >= ENEMY_BOMB_LIMIT:
            return False
        if self._tile_is_dangerous(tile):
            return False

        blast = self._calculate_blast(tile)
        player_targeted = self._entity_tile(self.player) in blast
        brick_targeted = any(self.map[y][x] == "B" for x, y in blast)
        if not player_targeted and not brick_targeted:
            return False

        return not any(
            other.active
            and other.identifier != enemy.identifier
            and self._entity_tile(other) in blast
            for other in self.enemies
        )

    def _find_escape_path(
        self,
        enemy: Enemy,
        start: tuple[int, int],
    ) -> list[tuple[int, int]]:
        future_blast = self._calculate_blast(start)
        queue = deque([start])
        previous: dict[tuple[int, int], tuple[int, int] | None] = {start: None}
        destination = None

        while queue:
            tile = queue.popleft()
            if tile != start and tile not in future_blast:
                destination = tile
                break
            for neighbor in self._neighbors(tile):
                if neighbor in previous or not self._tile_is_open(neighbor):
                    continue
                if self._bomb_at(neighbor) or self._tile_is_dangerous(neighbor):
                    continue
                previous[neighbor] = tile
                queue.append(neighbor)

        if destination is None:
            return []

        path = []
        tile = destination
        while tile != start:
            path.append(tile)
            tile = previous[tile]
        path.reverse()
        return path

    def _place_player_bomb(self) -> None:
        if self.player.bomb_cooldown > 0.0:
            return
        if sum(bomb.owner == -1 for bomb in self.bombs) >= PLAYER_BOMB_LIMIT:
            return
        tile = self._entity_tile(self.player)
        if self._bomb_at(tile):
            return
        bomb = self._new_bomb(-1, tile)
        self.player.bomb_grace.add(bomb.identifier)
        self.player.bomb_cooldown = BOMB_COOLDOWN

    def _place_enemy_bomb(
        self,
        enemy: Enemy,
        tile: tuple[int, int],
        escape_path: list[tuple[int, int]],
    ) -> None:
        bomb = self._new_bomb(enemy.identifier, tile)
        enemy.bomb_grace.add(bomb.identifier)
        enemy.escape_path = deque(escape_path)
        enemy.bomb_cooldown = ENEMY_BOMB_COOLDOWN

    def _new_bomb(self, owner: int, tile: tuple[int, int]) -> Bomb:
        bomb = Bomb(self.next_bomb_id, owner, tile)
        self.next_bomb_id += 1
        self.bombs.append(bomb)
        return bomb

    def _update_bombs(self, dt: float) -> None:
        for bomb in self.bombs:
            bomb.timer += dt

        queue = deque(bomb for bomb in self.bombs if bomb.timer >= BOMB_FUSE)
        detonated: set[int] = set()
        while queue:
            bomb = queue.popleft()
            if bomb.identifier in detonated or bomb not in self.bombs:
                continue
            detonated.add(bomb.identifier)
            self.bombs.remove(bomb)
            was_revealed = self.exit_revealed
            cells = self._calculate_blast(bomb.tile, destroy_bricks=True)
            self.explosions.append(Explosion(cells))

            if was_revealed and self.exit_tile in cells:
                self._spawn_enemy_at_exit()
            for other in self.bombs:
                if other.tile in cells and other.identifier not in detonated:
                    queue.append(other)

    def _update_explosions(self, dt: float) -> None:
        for explosion in self.explosions:
            explosion.timer += dt
        self.explosions = [
            explosion
            for explosion in self.explosions
            if explosion.timer < EXPLOSION_DURATION
        ]

    def _calculate_blast(
        self,
        center: tuple[int, int],
        destroy_bricks: bool = False,
    ) -> set[tuple[int, int]]:
        cells = {center}
        for dx, dy in DIRECTIONS.values():
            for distance in range(1, BLAST_RADIUS + 1):
                x = center[0] + dx * distance
                y = center[1] + dy * distance
                if not (0 <= x < MAP_WIDTH and 0 <= y < MAP_HEIGHT):
                    break
                tile = self.map[y][x]
                if tile in ("W", "S"):
                    break
                cells.add((x, y))
                if tile == "B":
                    if destroy_bricks:
                        self.map[y][x] = "G"
                        if (x, y) == self.exit_tile:
                            self.exit_revealed = True
                    break
        return cells

    def _apply_damage(self) -> None:
        dangerous = set().union(
            *(explosion.cells for explosion in self.explosions)
        ) if self.explosions else set()
        if not dangerous:
            return

        if self._entity_touches_tiles(self.player, dangerous):
            self._kill_player()
            return
        for enemy in self.enemies:
            if enemy.active and self._entity_touches_tiles(enemy, dangerous):
                enemy.active = False

    def _kill_player(self) -> None:
        if self.state != "playing":
            return
        self.player.alive = False
        self.player.moving = False
        self.state = "game_over"
        self.state_timer = 0.0

    def _position_is_blocked(
        self,
        entity: Player | Enemy,
        x: float,
        y: float,
    ) -> bool:
        rect = self._entity_rect(entity, x, y)
        left = rect.left // TILE_SIZE
        right = (rect.right - 1) // TILE_SIZE
        top = (rect.top - MAP_OFFSET_Y) // TILE_SIZE
        bottom = (rect.bottom - 1 - MAP_OFFSET_Y) // TILE_SIZE

        for tile_y in range(top, bottom + 1):
            for tile_x in range(left, right + 1):
                if not self._tile_is_open((tile_x, tile_y)):
                    return True

        for bomb in self.bombs:
            if bomb.identifier in entity.bomb_grace:
                continue
            if rect.colliderect(self._tile_rect(bomb.tile)):
                return True
        return False

    def _update_bomb_grace(self, entity: Player | Enemy) -> None:
        rect = self._entity_rect(entity)
        active_ids = {bomb.identifier for bomb in self.bombs}
        entity.bomb_grace.intersection_update(active_ids)
        for bomb in self.bombs:
            if bomb.identifier in entity.bomb_grace and not rect.colliderect(
                self._tile_rect(bomb.tile)
            ):
                entity.bomb_grace.remove(bomb.identifier)

    def _entity_touches_tiles(
        self,
        entity: Player | Enemy,
        tiles: set[tuple[int, int]],
    ) -> bool:
        rect = self._entity_rect(entity)
        return any(rect.colliderect(self._tile_rect(tile)) for tile in tiles)

    @staticmethod
    def _entity_rect(
        entity: Player | Enemy,
        x: float | None = None,
        y: float | None = None,
    ) -> pygame.Rect:
        entity_x = entity.x if x is None else x
        entity_y = entity.y if y is None else y
        return pygame.Rect(round(entity_x) + 2, round(entity_y) + 2, 12, 12)

    @staticmethod
    def _entity_tile(entity: Player | Enemy) -> tuple[int, int]:
        rect = Game._entity_rect(entity)
        return (
            rect.centerx // TILE_SIZE,
            (rect.centery - MAP_OFFSET_Y) // TILE_SIZE,
        )

    @staticmethod
    def _tile_rect(tile: tuple[int, int]) -> pygame.Rect:
        return pygame.Rect(
            tile[0] * TILE_SIZE,
            MAP_OFFSET_Y + tile[1] * TILE_SIZE,
            TILE_SIZE,
            TILE_SIZE,
        )

    def _tile_is_open(self, tile: tuple[int, int]) -> bool:
        x, y = tile
        return (
            0 <= x < MAP_WIDTH
            and 0 <= y < MAP_HEIGHT
            and self.map[y][x] == "G"
        )

    def _bomb_at(self, tile: tuple[int, int]) -> Bomb | None:
        return next((bomb for bomb in self.bombs if bomb.tile == tile), None)

    def _tile_is_dangerous(self, tile: tuple[int, int]) -> bool:
        return any(tile in self._calculate_blast(bomb.tile) for bomb in self.bombs) or any(
            tile in explosion.cells for explosion in self.explosions
        )

    @staticmethod
    def _neighbors(tile: tuple[int, int]):
        for dx, dy in DIRECTIONS.values():
            yield tile[0] + dx, tile[1] + dy

    def _occupied_enemy_tiles(self, excluded: int | None = None) -> set[tuple[int, int]]:
        return {
            self._entity_tile(enemy)
            for enemy in self.enemies
            if enemy.active and enemy.identifier != excluded
        }

    def _face_tile(self, enemy: Enemy, tile: tuple[int, int]) -> None:
        current = self._entity_tile(enemy)
        dx = tile[0] - current[0]
        dy = tile[1] - current[1]
        if dx < 0:
            enemy.direction = "left"
        elif dx > 0:
            enemy.direction = "right"
        elif dy < 0:
            enemy.direction = "up"
        elif dy > 0:
            enemy.direction = "down"

    def _update_camera(self) -> None:
        view_height = SCREEN_HEIGHT - MAP_OFFSET_Y
        max_x = MAP_WIDTH * TILE_SIZE - SCREEN_WIDTH
        max_y = MAP_HEIGHT * TILE_SIZE - view_height
        desired_x = self.player.x + TILE_SIZE / 2 - SCREEN_WIDTH / 2
        desired_y = (
            self.player.y - MAP_OFFSET_Y + TILE_SIZE / 2 - view_height / 2
        )
        self.camera_x = max(0, min(int(desired_x), max_x)) // TILE_SIZE * TILE_SIZE
        self.camera_y = max(0, min(int(desired_y), max_y)) // TILE_SIZE * TILE_SIZE

    def _draw_map(self, surface: pygame.Surface) -> None:
        tiles = self.stage_2_tiles if self.stage >= 2 else self.assets.tiles
        for y, row in enumerate(self.map):
            screen_y = MAP_OFFSET_Y + y * TILE_SIZE - self.camera_y
            if screen_y <= -TILE_SIZE or screen_y >= SCREEN_HEIGHT:
                continue
            for x, tile in enumerate(row):
                screen_x = x * TILE_SIZE - self.camera_x
                if screen_x <= -TILE_SIZE or screen_x >= SCREEN_WIDTH:
                    continue
                surface.blit(tiles[tile], (screen_x, screen_y))

    def _draw_placeables(self, surface: pygame.Surface) -> None:
        if self.exit_revealed:
            self._blit_tile(surface, self.assets.exit_door, self.exit_tile)

        for bomb in self.bombs:
            frame = int(bomb.timer / 0.2) % len(self.assets.bombs)
            self._blit_tile(surface, self.assets.bombs[frame], bomb.tile)

        for explosion in self.explosions:
            frame = min(
                int(explosion.timer / (EXPLOSION_DURATION / len(self.assets.explosions))),
                len(self.assets.explosions) - 1,
            )
            sprite = self.assets.explosions[frame]
            for tile in explosion.cells:
                x = tile[0] * TILE_SIZE - self.camera_x - 8
                y = MAP_OFFSET_Y + tile[1] * TILE_SIZE - self.camera_y - 8
                surface.blit(sprite, (x, y))

    def _draw_entities(self, surface: pygame.Surface) -> None:
        entities = [enemy for enemy in self.enemies if enemy.active]
        if self.player.alive:
            entities.append(self.player)
        entities.sort(key=lambda entity: entity.y)

        for entity in entities:
            if isinstance(entity, Player):
                frames = self.assets.player[entity.direction]
                frame = int(entity.animation_time / 0.128) % 3 if entity.moving else 0
            else:
                frames = self.assets.enemy[entity.direction]
                frame = int(entity.animation_time / 0.128) % 3
            x = round(entity.x) - self.camera_x
            y = round(entity.y) - self.camera_y - (frames[frame].get_height() - TILE_SIZE)
            surface.blit(frames[frame], (x, y))

        if not self.player.alive:
            frame = min(int(self.state_timer / 0.128), len(self.assets.dead) - 1)
            sprite = self.assets.dead[frame]
            surface.blit(
                sprite,
                (
                    round(self.player.x) - self.camera_x,
                    round(self.player.y) - self.camera_y - (sprite.get_height() - TILE_SIZE),
                ),
            )

    def _blit_tile(
        self,
        surface: pygame.Surface,
        sprite: pygame.Surface,
        tile: tuple[int, int],
    ) -> None:
        surface.blit(
            sprite,
            (
                tile[0] * TILE_SIZE - self.camera_x,
                MAP_OFFSET_Y + tile[1] * TILE_SIZE - self.camera_y,
            ),
        )

    def _draw_title(self, surface: pygame.Surface) -> None:
        logo_x = (SCREEN_WIDTH - self.assets.logo.get_width()) // 2
        surface.blit(self.assets.logo, (logo_x, 42))
        if int(self.state_timer * 2) % 2 == 0:
            self._draw_centered(surface, "PRESSIONE ENTER", 118, scale=1)
        self._draw_centered(
            surface,
            "SETAS/WASD: MOVER  ESPACO: BOMBA",
            150,
            scale=1,
        )

    def _draw_centered(
        self,
        surface: pygame.Surface,
        text: str,
        y: int,
        scale: int = 2,
    ) -> None:
        width = (len(text) * 6 - 1) * scale
        x = (SCREEN_WIDTH - width) // 2
        self._draw_pixel_text(surface, text, x + 1, y + 1, scale, COLOR_SHADOW)
        self._draw_pixel_text(surface, text, x, y, scale, COLOR_TEXT)

    @staticmethod
    def _draw_pixel_text(
        surface: pygame.Surface,
        text: str,
        x: int,
        y: int,
        scale: int,
        color: tuple[int, int, int],
    ) -> None:
        for char_index, char in enumerate(text):
            glyph = PIXEL_FONT.get(char, PIXEL_FONT[" "])
            for row, pattern in enumerate(glyph):
                for column, pixel in enumerate(pattern):
                    if pixel == "1":
                        pygame.draw.rect(
                            surface,
                            color,
                            (
                                x + (char_index * 6 + column) * scale,
                                y + row * scale,
                                scale,
                                scale,
                            ),
                        )
