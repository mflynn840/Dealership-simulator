using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Vehicles
{
    [RequireComponent(typeof(Rigidbody))]
    public class VehicleController : MonoBehaviour, IInteractable
    {
        [Header("Binding")]
        public VehicleInstance instance;

        [Header("Driving")]
        [SerializeField] private float engineForce = 2500f;
        [SerializeField] private float brakeForce = 3000f;
        public float SteerSpeed = 40f;
        [SerializeField] private float maxSteerAngle = 30f;
        [SerializeField] private bool isPlayerDriving;

        private Rigidbody rb;
        private WheelCollider[] wheelColliders;
        private Transform[] wheelMeshes;
        private float currentSpeed;

        public bool IsPlayerDriving => isPlayerDriving;

        private void Awake()
        {
            rb = GetComponent<Rigidbody>();
            wheelColliders = GetComponentsInChildren<WheelCollider>();
            wheelMeshes = new Transform[wheelColliders.Length];
            for (int i = 0; i < wheelColliders.Length; i++)
            {
                if (wheelMeshes[i] != null)
                    wheelMeshes[i] = wheelColliders[i].transform; // placeholder
            }
        }

        private void Update()
        {
            if (!isPlayerDriving) return;

            float throttle = Input.GetAxis("Vertical");
            float steering = Input.GetAxis("Horizontal");
            float brake = Input.GetAxis("Brake") != 0 ? 1f : 0f;

            currentSpeed = rb.linearVelocity.magnitude * 3.6f; // km/h

            foreach (var wc in wheelColliders)
            {
                var marker = wc.GetComponent<WheelMarker>();
                if (marker == null) continue;
                if (marker.isFrontWheel)
                {
                    float speedFactor = Mathf.Clamp01(currentSpeed / SteerSpeed);
                    wc.steerAngle = steering * maxSteerAngle * (1f - speedFactor * 0.4f);
                }
                wc.motorTorque = throttle * engineForce * (instance != null ? instance.definition.acceleration / 8f : 1f);
                wc.brakeTorque = brake * brakeForce;
            }
        }

        public string GetPromptText() => "Press E to enter " + (instance != null ? instance.definition.modelName : "vehicle");
        public bool CanInteract(GameObject interactor) => !isPlayerDriving;
        public void Interact(GameObject interactor)
        {
            isPlayerDriving = true;
            GameEvents.PublishNotify("You got into the " + (instance != null ? instance.definition.modelName : "car"));
        }

        public void ExitVehicle()
        {
            isPlayerDriving = false;
        }
    }
}
