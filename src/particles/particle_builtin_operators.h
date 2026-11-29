#pragma once

class CParticleSystemMgr;
// Registration groups are assembled into the full built-in registry only once
// every required group has been migrated and validated.
void RegisterParticleDecayOperators(CParticleSystemMgr &manager);
void RegisterParticleRandomInitializers(CParticleSystemMgr &manager);
void RegisterParticleSequenceInitializers(CParticleSystemMgr &manager);
void RegisterParticleRotationOperators(CParticleSystemMgr &manager);
void RegisterParticleBurstEmitter(CParticleSystemMgr &manager);
void RegisterParticleMaintainEmitter(CParticleSystemMgr &manager);
void RegisterParticleContinuousEmitter(CParticleSystemMgr &manager);
void RegisterParticleNoiseEmitter(CParticleSystemMgr &manager);
void RegisterParticleEmitters(CParticleSystemMgr &manager);
void RegisterParticleMovementOperator(CParticleSystemMgr &manager);
void RegisterParticleForces(CParticleSystemMgr &manager);
void RegisterParticlePlaneConstraint(CParticleSystemMgr &manager);
void RegisterParticleBoxConstraint(CParticleSystemMgr &manager);
void RegisterParticleDistanceConstraint(CParticleSystemMgr &manager);
void RegisterParticlePathConstraint(CParticleSystemMgr &manager);
void RegisterParticleWorldCollideConstraint(CParticleSystemMgr &manager);
void RegisterParticleWorldTraceConstraint(CParticleSystemMgr &manager);
void RegisterParticleConstraints(CParticleSystemMgr &manager);
void RegisterParticlePositionOffsetInitializer(CParticleSystemMgr &manager);

void RegisterParticleSimpleFadeOperators(CParticleSystemMgr &manager);

void RegisterParticleClampOperators(CParticleSystemMgr &manager);

void RegisterParticleNormalizeVectorOperator(CParticleSystemMgr &manager);

void RegisterParticleRemapScalarOperator(CParticleSystemMgr &manager);

void RegisterParticleRemapVelocityOperator(CParticleSystemMgr &manager);

void RegisterParticleMaxVelocityOperator(CParticleSystemMgr &manager);

void RegisterParticlePlaneCullOperator(CParticleSystemMgr &manager);

void RegisterParticleDistanceCullOperator(CParticleSystemMgr &manager);

void RegisterParticleModelCullOperator(CParticleSystemMgr &manager);

void RegisterParticleModelCullInitializer(CParticleSystemMgr &manager);

void RegisterParticleRemapScalarInitializer(CParticleSystemMgr &manager);

void RegisterParticleRemapScalarToVectorInitializer(CParticleSystemMgr &manager);

void RegisterParticleProjectedRenderer(CParticleSystemMgr &manager);

void RegisterParticleScreenVelocityRenderer(CParticleSystemMgr &manager);

void RegisterParticleModelRenderer(CParticleSystemMgr &manager);

void RegisterParticleBlobRenderer(CParticleSystemMgr &manager);
void RegisterParticleRopeRenderer(CParticleSystemMgr &manager);
void RegisterParticleTrailRenderer(CParticleSystemMgr &manager);
void RegisterParticleSpriteRenderer(CParticleSystemMgr &manager);
void RegisterParticleNormalLockOperator(CParticleSystemMgr &manager);
void RegisterParticleNormalAlignInitializer(CParticleSystemMgr &manager);
void RegisterParticleNormalOffsetInitializer(CParticleSystemMgr &manager);

void RegisterParticleCPVelocityInitializers(CParticleSystemMgr &manager);

void RegisterParticleBoxInitializer(CParticleSystemMgr &manager);

void RegisterParticleOrientationOperators(CParticleSystemMgr &manager);

void RegisterParticleDampenOperator(CParticleSystemMgr &manager);

void RegisterParticlePositionLockOperator(CParticleSystemMgr &manager);

void RegisterParticleBoneLockOperator(CParticleSystemMgr &manager);

void RegisterParticleCPDistanceOperators(CParticleSystemMgr &manager);

void RegisterParticleCPPercentageOperators(CParticleSystemMgr &manager);

void RegisterParticleDistanceToCPOperator(CParticleSystemMgr &manager);

void RegisterParticleCPPlacementOperators(CParticleSystemMgr &manager);

void RegisterParticleBoundsVolumeOperator(CParticleSystemMgr &manager);

void RegisterParticleAverageScalarOperator(CParticleSystemMgr &manager);

void RegisterParticleCPDirectionOperator(CParticleSystemMgr &manager);

void RegisterParticleCPScalarOperator(CParticleSystemMgr &manager);

void RegisterParticleCPVectorOperator(CParticleSystemMgr &manager);

void RegisterParticleCPVelocityVectorOperator(CParticleSystemMgr &manager);

void RegisterParticleCPSpeedOperator(CParticleSystemMgr &manager);

void RegisterParticleSpeedOperator(CParticleSystemMgr &manager);

void RegisterParticleDirectionToCPOperator(CParticleSystemMgr &manager);

void RegisterParticleDotRemapOperator(CParticleSystemMgr &manager);

void RegisterParticleSequentialDifferenceOperator(CParticleSystemMgr &manager);

void RegisterParticleCPOrientationOperators(CParticleSystemMgr &manager);

void RegisterParticleCPOffsetOperator(CParticleSystemMgr &manager);
