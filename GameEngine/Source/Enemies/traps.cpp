#include "traps.hpp"

#include <cmath>
#include <vector>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"

static const float ROPE_LENGTH = 3.6f;
static const float SWING_ANGLE = 62.0f;		// degrees
static const float SWING_SPEED = 1.7f;		// radians in a second
static const float SPIN_SPEED = 70.0f;		// degrees in a second

// Rows of spikes on the mountain trail and in Barrel Alley: x, z, turn
static const glm::vec3 SPIKES[] =
{
	glm::vec3(-34.0f, 7.0f, 90.0f), glm::vec3(-46.0f, 13.0f, 90.0f),
	glm::vec3(-3.0f, -22.0f, 0.0f), glm::vec3(3.0f, -31.0f, 0.0f), glm::vec3(-1.5f, -45.0f, 0.0f), glm::vec3(3.5f, -45.0f, 0.0f)
};

// Wrecking balls that swing over the mountain trail: x, z
static const glm::vec2 BALLS[] = { glm::vec2(0.0f, -26.5f), glm::vec2(0.0f, -39.0f) };

// The spinning arm on the large platform of the lagoon
static const glm::vec3 SPINNER(49.5f, 0.2f, 9.0f);

static std::vector<Node*> spikes;
static std::vector<Node*> balls;
static std::vector<Node*> spinners;

void createTraps()
{
	spikes.clear();
	balls.clear();
	spinners.clear();

	for (const glm::vec3& s : SPIKES)
		spikes.push_back(addObject(enemies, "Spikes", "spikes", "camp", glm::vec3(s.x, getTerrainHeight(s.x, s.y), s.y), s.z));

	for (const glm::vec2& b : BALLS)
	{
		glm::vec3 place(b.x, getTerrainHeight(b.x, b.y), b.y);
		Node* beam = addObject(environment, "Gallows", "gallows_beam", "camp", place, 0.0f, WHOLE_MODEL);
		for (float x : { -3.1f, 3.1f })
			addObject(beam, "Post", "gallows_post", "camp", glm::vec3(x, 0.0f, 0.0f), 0.0f, TRUNK);

		// The rope turns around its upper end, so the ball at its lower end swings
		balls.push_back(addObject(enemies, "WreckingBall", "wrecking_ball", "camp", place + glm::vec3(0.0f, 4.9f, 0.0f)));
	}

	spinners.push_back(addObject(enemies, "Spinner", "spinner", "camp", SPINNER, 0.0f, TRUNK));
}

// Hurts the player if one point of a moving trap touches them. before and now = the matrix of the trap in two steps
static void checkPoint(const glm::mat4& before, const glm::mat4& now, glm::vec3 point, float radius, float dt)
{
	glm::vec3 oldPlace = glm::vec3(before * glm::vec4(point, 1.0f));
	glm::vec3 place = glm::vec3(now * glm::vec4(point, 1.0f));
	Box box = { place - glm::vec3(radius), place + glm::vec3(radius), false };

	if (player.invulnerableTime <= 0.0f && overlaps(box, getBodyBox(player.node->position)))
	{
		glm::vec3 velocity = (place - oldPlace) / dt;
		hurtPlayer(getDamage(glm::length(velocity - player.velocity)));
	}
}

// Like in the 2D game: walking through spikes is a small hit, falling on them is a hard one
static void checkSpikes(const Node& node)
{
	glm::vec3 half = node.rotation.y == 0.0f ? glm::vec3(1.4f, 0.0f, 0.4f) : glm::vec3(0.4f, 0.0f, 1.4f);
	Box box = { node.position - half, node.position + half + glm::vec3(0.0f, 0.42f, 0.0f), false };

	if (player.invulnerableTime <= 0.0f && overlaps(box, getBodyBox(player.node->position)))
		hurtPlayer(getDamage(glm::length(player.impactVelocity)));
}

void updateTraps(float dt)
{
	for (Node* node : spikes)
		checkSpikes(*node);

	float time = (float)gameTime * getDifficulty();

	for (size_t i = 0; i < balls.size(); i++)
	{
		glm::mat4 before = balls[i]->getWorldMatrix();
		balls[i]->rotation.z = SWING_ANGLE * std::sin(SWING_SPEED * time + 1.5f * i);
		checkPoint(before, balls[i]->getWorldMatrix(), glm::vec3(0.0f, -ROPE_LENGTH, 0.0f), 0.5f, dt);
	}

	for (Node* spinner : spinners)
	{
		glm::mat4 before = spinner->getWorldMatrix();
		spinner->rotation.y = std::fmod(SPIN_SPEED * time, 360.0f);
		for (float x : { -2.5f, -1.8f, -1.1f, 1.1f, 1.8f, 2.5f })
			checkPoint(before, spinner->getWorldMatrix(), glm::vec3(x, 0.55f, 0.0f), 0.2f, dt);
	}
}
