#include <charPipeline/light.h>
#include <dolphin/os/OSAlloc.h>

void LITXForm(Light *light, Mtx view)
{
	Mtx matrix;

	CTRLBuildMatrix(&light->control, matrix);
	if (light->parentMatrix != NULL) {
		MTXConcat(light->parentMatrix, matrix, matrix);
	}
	MTXConcat(view, matrix, matrix);
	MTXMultVec(matrix, &light->position, &light->transformedPosition);
	MTXInverse(matrix, matrix);
	MTXTranspose(matrix, matrix);
	MTXMultVec(matrix, &light->direction, &light->transformedDirection);
}

void LITInitColor(Light *light, GXColor *color)
{
	light->color = *color;
}

void LITInitDir(Light *light, f32 x, f32 y, f32 z)
{
	light->direction.x = x;
	light->direction.y = y;
	light->direction.z = z;
}

void LITInitPos(Light *light, f32 x, f32 y, f32 z)
{
	light->position.x = x;
	light->position.y = y;
	light->position.z = z;
}

void LITAlloc(Light **light)
{
	*light = OSAlloc(sizeof(**light));
	(*light)->position.x = (*light)->position.y = (*light)->position.z = 0.0f;
	(*light)->direction.x = (*light)->direction.y = 0.0f;
	(*light)->direction.z = 1.0f;
	(*light)->parentMatrix = NULL;
	(*light)->next = NULL;
	(*light)->control.type = 0;
}
