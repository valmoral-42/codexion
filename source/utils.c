/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:05 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:27:27 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

void	ft_usleep(t_coder *coder, long time_in_ms)
{
	long	target_time;

	target_time = get_time() + time_in_ms;
	while (get_time() < target_time && check_stop(coder) == 0)
		usleep(100);
}

int	check_stop(t_coder *coder)
{
	int	status;

	pthread_mutex_lock(coder->stop_mutex);
	status = *(coder->stop_flag);
	pthread_mutex_unlock(coder->stop_mutex);
	return (status);
}

void	print_status(t_coder *coder, char *status)
{
	long	time;

	pthread_mutex_lock(coder->print_mutex);
	if (check_stop(coder) == 0)
	{
		time = get_time() - coder->params->start_time;
		printf("%ld %d %s\n", time, coder->id, status);
	}
	pthread_mutex_unlock(coder->print_mutex);
}

void	clean_data(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->params.number_of_coders)
	{
		pthread_mutex_destroy(&data->coders[i].coder_mutex);
		pthread_mutex_destroy(&data->dongles[i].mutex);
		pthread_cond_destroy(&data->dongles[i].cond);
		free(data->dongles[i].heap.requests);
		i++;
	}
	pthread_mutex_destroy(&data->print_mutex);
	pthread_mutex_destroy(&data->stop_mutex);
	free(data->dongles);
	free(data->coders);
}
