#include "KzWerkzeug.h"
void UKzWerkzeug::VolleUV(UStaticMesh* M)
{
#if WITH_EDITOR
	if (!M || !M->GetNumSourceModels()) return; auto& B = M->GetSourceModel(0).BuildSettings; if (B.bUseFullPrecisionUVs) return; M->Modify(); B.bUseFullPrecisionUVs = true; B.bGenerateLightmapUVs = false; M->Build(true); M->MarkPackageDirty();
#endif
}
