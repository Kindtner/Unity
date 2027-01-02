#pragma once
#include "Form.h"

/** Gebäude, die das Spiel selbst berechnet: ein Netz je Baustoff, Plätze heißen wie die Stoffe. Maße in Metern, Tür nach -Y. */
namespace Baukasten
{
	/** Leer, wenn es zu diesem Namen keinen Bauplan gibt. */
	TMap<FName, FNetzdaten> Plan(const FString& Id);
	UStaticMesh* Hole(const FString& Id);
}
