[shader("fragment")]
float4 fragmentMain(): SV_Target{
	return float4(1.0,0,0,1.0);
}


[shader("vertex")]
float4 vertexMain( uint vertexID: SV_VertexID): SV_Position{
	float2 positions[3];
	positions[0].x = -0.5;
	positions[0].y = -0.5;

	positions[1].x = 0.5;
	positions[1].y = -0.5;


	positions[2].x = 0.0;
	positions[2].y = 0.5;

	return float4(positions[vertexID],0.0,1.0);
}
