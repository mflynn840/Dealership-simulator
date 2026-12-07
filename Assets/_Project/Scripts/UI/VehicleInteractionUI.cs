using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;

namespace PineRidge.UI
{
    public class VehicleInteractionUI : MonoBehaviour
    {
        [SerializeField] private GameObject interactionPrompt;
        [SerializeField] private UnityEngine.UI.Text promptText;

        private IInteractable currentInteractable;

        private void Update()
        {
            // Find interactable in range
            var hits = Physics.OverlapSphere(transform.position, 3f);
            foreach (var hit in hits)
            {
                var inter = hit.GetComponent<IInteractable>();
                if (inter != null)
                {
                    currentInteractable = inter;
                    break;
                }
            }

            if (currentInteractable != null)
            {
                if (interactionPrompt != null) interactionPrompt.SetActive(true);
                if (promptText != null) promptText.text = currentInteractable.GetPromptText();
            }
            else
            {
                if (interactionPrompt != null) interactionPrompt.SetActive(false);
                currentInteractable = null;
            }
        }
    }
}