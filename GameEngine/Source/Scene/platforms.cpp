#include "platforms.hpp"

#include <cmath>
#include <iterator>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "scene.hpp"
#include "terrain.hpp"
#include "trails.hpp"

// A sinking platform goes down while somebody stands on it. A raft swims there and back
enum PlatformType { STILL, SINKING, RAFT, POST, BRIDGE };

static const char* FILES[] = { "platform", "shaky_platform", "raft", "post", "log_bridge" };

struct Platform
{
	PlatformType type;
	float x, z;
	float size;				// 1 = 3 x 3 m, for a post 1.2 m
	float swimX = 0.0f;		// how far a raft swims to each side
	float swimZ = 0.0f;
};

static const Platform PLATFORMS[] =
{
	{ STILL, 40.5f, 10.0f, 1.0f }, { STILL, 45.0f, 8.0f, 1.0f }, { SINKING, 49.5f, 10.5f, 1.0f }, { STILL, 54.0f, 8.5f, 1.0f },
	{ SINKING, 58.5f, 6.0f, 1.0f }, { SINKING, 63.0f, 8.0f, 1.0f }, { STILL, 69.0f, 6.0f, 2.0f },
	{ RAFT, 75.5f, 4.5f, 1.0f, 0.0f, 3.5f }, { RAFT, 80.0f, 3.0f, 1.0f, 0.0f, -3.5f }, { STILL, 86.5f, 1.0f, 2.4f },

	{ POST, 92.5f, 0.0f, 1.6f }, { POST, 95.5f, 1.5f, 1.6f }, { POST, 98.5f, 0.0f, 1.6f }, { POST, 101.5f, -1.5f, 1.6f }, { POST, 104.5f, -0.5f, 1.6f },
	{ STILL, 108.5f, -2.0f, 1.0f }, { BRIDGE, 114.0f, -2.0f, 1.0f }, { STILL, 112.0f, -7.0f, 1.0f }, { STILL, 116.0f, 3.0f, 1.0f }, { STILL, 119.5f, -3.0f, 1.0f },
	{ STILL, 125.5f, -4.0f, 2.0f }, { SINKING, 131.0f, -6.0f, 1.0f }, { SINKING, 135.0f, -8.5f, 1.0f }, { STILL, 141.0f, -9.0f, 2.4f },

	{ RAFT, 152.5f, -10.0f, 1.0f, 5.5f, 0.0f }, { STILL, 165.5f, -11.0f, 2.0f }, { POST, 171.0f, -12.5f, 1.6f }, { POST, 174.0f, -11.5f, 1.6f },
	{ STILL, 180.0f, -13.0f, 2.4f }
};

static const float RAFT_LEVEL = -0.2f;
static const float RAFT_SPEED = 0.8f;		// radians in a second
static const float SINKING_SPEED = 0.6f;	// meters in a second

static Node* platforms = nullptr;

void createPlatforms()
{
	platforms = environment->addChild("Platforms");
	for (const Platform& p : PLATFORMS)
	{
		glm::vec3 place(p.x, p.type == RAFT ? RAFT_LEVEL : PLATFORM_LEVEL, p.z);
		Node* node = addObject(platforms, "Platform", FILES[p.type], getTrailTextures(LAGOON), place, 0.0f, p.type == SINKING || p.type == RAFT ? MOVING : SOLID);
		node->scale = glm::vec3(p.size, 1.0f, p.size);
	}
}

// Is the player standing on this platform of 3 x 3 m? One foot is enough, also on the lower edge around the planks
static bool isUsed(const Node& platform)
{
	glm::vec3 difference = glm::abs(player.node->position - platform.position);
	return player.onGround && difference.x < 1.65f && difference.z < 1.65f && difference.y < 0.3f;
}

void updatePlatforms(float dt)
{
	for (size_t i = 0; i < std::size(PLATFORMS); i++)
	{
		const Platform& p = PLATFORMS[i];
		Node& node = *platforms->children[i];
		if (p.type != SINKING && p.type != RAFT)
			continue;

		glm::vec3 before = node.position;
		bool carriesPlayer = isUsed(node);

		if (p.type == SINKING)
		{
			float speed = carriesPlayer ? -SINKING_SPEED * getDifficulty() : SINKING_SPEED;
			node.position.y = glm::clamp(node.position.y + speed * dt, -3.0f, PLATFORM_LEVEL);
		}
		else
		{
			float swing = (float)std::sin(gameTime * RAFT_SPEED * getDifficulty());
			node.position.x = p.x + p.swimX * swing;
			node.position.z = p.z + p.swimZ * swing;
		}

		// The player goes wherever the platform goes
		if (carriesPlayer)
			player.node->position += node.position - before;
	}
}
