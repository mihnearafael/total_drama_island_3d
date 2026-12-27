#include "pickups.hpp"

#include <algorithm>
#include <string>

#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Tasks/tasks.hpp"

static const float TOUCH_DISTANCE = 1.1f;
static const float MAX_HEARTS = 3.0f;

int marshmallows = 0;
int allMarshmallows = 0;

void addPickup(const std::string& file, glm::vec3 position)
{
	Node* pickup = addObject(items, file, file, "camp", position);
	pickup->shader = itemShader.get();
	pickup->scale = glm::vec3(1.4f);

	if (file == "marshmallow")
		allMarshmallows++;
}

static void takePickup(const std::string& name)
{
	if (name == "marshmallow")
	{
		marshmallows++;
	}
	else if (name == "heart")
	{
		player.hearts = std::min(player.hearts + 1.0f, MAX_HEARTS);
		showMessage("Chris", "A heart! You will need it.");
	}
	else if (name == "idol")
	{
		player.hasIdol = true;
		showMessage("Chris", "An immunity idol! The next hit will not hurt you.");
	}
}

void updatePickups()
{
	for (std::unique_ptr<Node>& item : items->children)
	{
		// A heart waits until it is needed
		bool isPickup = item->name == "marshmallow" || item->name == "idol" || (item->name == "heart" && player.hearts < MAX_HEARTS);

		if (isPickup && item->visible && glm::distance(getPlayerCenter(), item->position) < TOUCH_DISTANCE)
		{
			item->visible = false;
			takePickup(item->name);
		}
	}
}

// At most 70 points for the marshmallows and 30 for the hearts
const char* getRank()
{
	float points = 70.0f * marshmallows / std::max(allMarshmallows, 1) + 10.0f * player.hearts;

	if (points >= 90.0f)
		return "S";
	if (points >= 70.0f)
		return "A";
	if (points >= 45.0f)
		return "B";
	return "C";
}
